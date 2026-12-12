import hashlib
import zlib

# Research-only host oracle. No writes, loader, or library.idx changes.
MAX_ROM = 8 * 1024 * 1024
MAX_PATCH = 32 * 1024 * 1024
MAX_STAGES = 16

class Invalid(ValueError):
    pass

def require(ok, code):
    if not ok:
        raise Invalid(code)

def crc(data):
    return "%08X" % (zlib.crc32(data) & 0xffffffff)

def sha(data):
    return hashlib.sha256(data).hexdigest()

def bps(source, patch, limit=MAX_ROM):
    require(19 <= len(patch) <= MAX_PATCH and patch[:4] == b"BPS1", "BPS_MAGIC_SIZE")
    end = len(patch)-12
    s, t, p = (int.from_bytes(patch[i:i+4], "little") for i in (end,end+4,end+8))
    require(zlib.crc32(patch[:-4]) == p, "BPS_PATCH_CRC")
    pos = 4
    def vli():
        nonlocal pos
        n, shift = 0, 1
        for _ in range(5):
            require(pos < end, "BPS_TRUNCATED_VLI")
            byte = patch[pos]; pos += 1
            n += (byte & 127)*shift
            require(n <= 0xffffffff, "BPS_VLI_RANGE")
            if byte & 128:
                return n
            shift <<= 7
            n += shift
        raise Invalid("BPS_VLI_RANGE")
    size, target, meta = vli(), vli(), vli()
    require(size == len(source), "BPS_SOURCE_SIZE")
    require(zlib.crc32(source) == s, "BPS_SOURCE_CRC")
    require(0 < target <= limit, "BPS_TARGET_SIZE")
    require(meta <= end-pos, "BPS_METADATA")
    pos += meta
    out = bytearray()
    sr = tr = 0
    def delta():
        n = vli()
        return -(n >> 1) if n & 1 else n >> 1
    while len(out) < target:
        action = vli()
        mode, n = action & 3, (action >> 2)+1
        require(n <= target-len(out), "BPS_OUTPUT_RANGE")
        if mode == 0:
            start = len(out)
            require(start+n <= size, "BPS_SOURCE_READ")
            out.extend(source[start:start+n])
        elif mode == 1:
            require(n <= end-pos, "BPS_LITERAL")
            out.extend(patch[pos:pos+n]);pos += n
        elif mode == 2:
            sr += delta()
            require(0 <= sr <= size and n <= size-sr, "BPS_SOURCE_COPY")
            out.extend(source[sr:sr+n]);sr += n
        else:
            tr += delta()
            require(0 <= tr < len(out), "BPS_TARGET_COPY")
            for _ in range(n):
                out.append(out[tr]);tr += 1
    require(pos == end, "BPS_TRAILING_ACTIONS")
    require(zlib.crc32(out) == t, "BPS_TARGET_CRC")
    return bytes(out)

def ips(source, patch, mode, limit=MAX_ROM):
    require(8 <= len(patch) <= MAX_PATCH and patch[:5] == b"PATCH", "IPS_MAGIC_SIZE")
    require(mode in ("headered","headerless"), "IPS_HEADER_MODE")
    adj = 512 if mode == "headered" else 0
    pos = 5
    out = bytearray(source)
    spans = []
    def take(n):
        nonlocal pos
        require(n <= len(patch)-pos, "IPS_TRUNCATED")
        x = patch[pos:pos+n];pos += n
        return x
    while True:
        off = take(3)
        if off == b"EOF":
            break
        offset = int.from_bytes(off,"big")
        n = int.from_bytes(take(2),"big")
        if n:
            data = take(n)
        else:
            n = int.from_bytes(take(2),"big")
            require(n > 0, "IPS_ZERO_RLE")
            data = take(1)*n
        # Header-stripped pipeline: refuse records touching copier prefix,
        # rather than silently discard authored bytes.
        require(offset >= adj, "IPS_COPIER_PREFIX")
        offset -= adj
        require(offset+n <= limit, "IPS_OUTPUT_RANGE")
        if offset+n > len(out):
            out.extend(bytes(offset+n-len(out)))
        out[offset:offset+n] = data
        spans.append((offset,offset+n))
    tail = len(patch)-pos
    require(tail in (0,3), "IPS_TRAILING")
    if tail:
        size = int.from_bytes(take(3),"big")-adj
        require(0 < size <= limit, "IPS_FINAL_SIZE")
        if size > len(out):
            out.extend(bytes(size-len(out)))
        else:
            del out[size:]
    return bytes(out), spans

def identity(data):
    return {"size":len(data),"crc32":crc(data),"sha256":sha(data)}

def canonical_path(path):
    require(type(path) is str and path and len(path.encode("cp1252")) <= 191, "PATH")
    for c in path.split("/"):
        require(c and c not in (".","..") and c[-1] not in " .", "PATH")
        require(not any(ord(x)<32 or ord(x)==127 or x in '\\\\:<>\"|?*' for x in c), "PATH")
    require(path.split("/")[0].lower() != "sd2snes", "PATH")

def validate(profile, original, files, limit=MAX_ROM):
    """files: exact canonical path -> immutable bytes, resolved by caller.
    Returns only identity/diagnostics; never returns a partial ROM.
    """
    require(type(limit) is int and 0 < limit <= MAX_ROM,"LIMIT")
    require(profile["version"] == 1,"VERSION")
    base=profile["base"]
    canonical_path(base["path"])
    require(base["path"].lower().endswith((".sfc",".smc")),"BASE_TYPE")
    header=base["copier_header"]
    require(type(header) is int and header in (0,512),"BASE_HEADER")
    require(header == (512 if len(original)%1024==512 else 0),"BASE_HEADER_SIZE")
    require(len(original)>header and len(original)-header<=limit,"BASE_SIZE")
    current=bytes(original[header:])
    require(identity(current)==base["identity"],"BASE_IDENTITY")
    stages=profile["stages"]
    require(type(stages) is list and 1<=len(stages)<=MAX_STAGES,"STAGE_COUNT")
    seen=set(); touched=[]; warnings=[]; results=[]
    for i,st in enumerate(stages,1):
        try:
            path=st["path"];canonical_path(path)
            require(path not in seen,"DUPLICATE_PATCH");seen.add(path)
            require(path in files,"PATCH_MISSING")
            patch=files[path]
            require(len(patch)<=MAX_PATCH and identity(patch)==st["patch"],"PATCH_CHANGED")
            require(identity(current)==st["input"],"STAGE_INPUT")
            if st["type"]=="bps":
                require(path.lower().endswith(".bps") and st["header"]=="headerless","BPS_CONVENTION")
                current=bps(current,patch,limit)
                touched=[] # no coordinate equivalence after arbitrary BPS
            elif st["type"]=="ips":
                require(path.lower().endswith(".ips"),"PATCH_TYPE")
                old_size=len(current)
                current,spans=ips(current,patch,st["header"],limit)
                warnings.append({"stage":i,"code":"IPS_NO_EMBEDDED_SOURCE_CRC"})
                if any(a<d and c<b for a,b in spans for c,d in touched):
                    warnings.append({"stage":i,"code":"IPS_OVERLAP"})
                if len(current)!=old_size:touched=[]
                else:touched.extend(spans)
            else:
                raise Invalid("PATCH_TYPE")
            require(identity(current)==st["output"],"STAGE_OUTPUT")
            results.append(identity(current))
        except Invalid as e:
            raise Invalid("stage %d: %s"%(i,e)) from None
    return {"final":identity(current),"stages":results,"warnings":warnings}
