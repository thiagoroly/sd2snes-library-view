import unittest, struct, zlib, copy
from validator import *

# Independent literal synthetic outputs and explicit BPS action encodings.
def bps_fixture(source,target,actions):
    assert len(source)<128 and len(target)<128
    p=b"BPS1"+bytes([128+len(source),128+len(target),128])+actions
    p+=struct.pack("<II",zlib.crc32(source),zlib.crc32(target))
    return p+struct.pack("<I",zlib.crc32(p))

BASE=b"ABCD"
IPS=b"PATCH\x00\x00\x01\x00\x01XEOF"
MID=b"AXCD"
# SourceRead 1; TargetRead 1 Y; SourceCopy 2 from offset 2;
# TargetCopy 4 from position 0, with overlapping target supported by decoder.
TARGET=b"AYCDAYCD"
BPS=bps_fixture(MID,TARGET,bytes([0x80,0x81,ord("Y"),0x86,0x84,0x8f,0x80]))
PATH1="Test/Test - Text.ips"
PATH2="Test/Test - Graphics.bps"
def stage(path,kind,p,src,dst,header="headerless"):
    return dict(path=path,type=kind,header=header,patch=identity(p),input=identity(src),output=identity(dst))
PROFILE=dict(version=1,base=dict(path="Test/Test.sfc",copier_header=0,identity=identity(BASE)),stages=[
    stage(PATH1,"ips",IPS,BASE,MID),stage(PATH2,"bps",BPS,MID,TARGET)])
FILES={PATH1:IPS,PATH2:BPS}
class Tests(unittest.TestCase):
    def test_chain(self):
        v=validate(PROFILE,BASE,FILES)
        self.assertEqual(v["final"],identity(TARGET))
        self.assertEqual(v["stages"],[identity(MID),identity(TARGET)])
        self.assertEqual(v["warnings"],[{"stage":1,"code":"IPS_NO_EMBEDDED_SOURCE_CRC"}])
    def test_reverse(self):
        p=copy.deepcopy(PROFILE);p["stages"].reverse()
        with self.assertRaisesRegex(Invalid,"stage 1: STAGE_INPUT"):validate(p,BASE,FILES)
    def test_changed(self):
        with self.assertRaisesRegex(Invalid,"PATCH_CHANGED"):validate(PROFILE,BASE,{**FILES,PATH1:IPS+b"x"})
    def test_missing(self):
        with self.assertRaisesRegex(Invalid,"PATCH_MISSING"):validate(PROFILE,BASE,{PATH1:IPS})
    def test_wrong_base(self):
        with self.assertRaisesRegex(Invalid,"BASE_IDENTITY"):validate(PROFILE,b"BBCD",FILES)
    def test_crc(self):
        with self.assertRaisesRegex(Invalid,"SOURCE_CRC"):bps(BASE,BPS)
        with self.assertRaisesRegex(Invalid,"SOURCE_SIZE"):bps(MID+b"X",BPS)
        with self.assertRaisesRegex(Invalid,"PATCH_CRC"):bps(MID,BPS[:-1]+bytes([BPS[-1]^1]))
        bad=bps_fixture(MID,b"ZZZZZZZZ",bytes([0x80,0x81,ord("Y"),0x86,0x84,0x8f,0x80]))
        with self.assertRaisesRegex(Invalid,"TARGET_CRC"):bps(MID,bad)
    def test_bps_bounds(self):
        with self.assertRaisesRegex(Invalid,"TARGET_SIZE"):bps(MID,BPS,7)
        with self.assertRaisesRegex(Invalid,"TARGET_COPY"):bps(b"A",bps_fixture(b"A",b"A",b"\x83\x80"))
        with self.assertRaisesRegex(Invalid,"SOURCE_COPY"):bps(b"A",bps_fixture(b"A",b"A",b"\x82\x84"))
        with self.assertRaisesRegex(Invalid,"TRAILING_ACTIONS"):bps(b"A",bps_fixture(b"A",b"A",b"\x80\x80"))
        with self.assertRaisesRegex(Invalid,"BPS_LITERAL"):bps(b"A",bps_fixture(b"A",b"B",b"\x81"))
        self.assertEqual(bps(b"ABCD",bps_fixture(b"ABCD",b"CD",b"\x86\x84")),b"CD")
        self.assertEqual(bps(b"A",bps_fixture(b"A",b"AAAA",b"\x80\x8b\x80")),b"AAAA")
    def test_ips(self):
        self.assertEqual(ips(BASE,IPS,"headerless")[0],MID)
        self.assertEqual(ips(BASE,b"PATCH\x00\x02\x01\x00\x01XEOF","headered")[0],MID)
        self.assertEqual(ips(BASE,b"PATCH\x00\x00\x06\x00\x00\x00\x02ZEOF","headerless")[0],b"ABCD\0\0ZZ")
        self.assertEqual(ips(BASE,b"PATCHEOF\x00\x00\x02","headerless")[0],b"AB")
        self.assertEqual(ips(BASE,b"PATCHEOF\x00\x00\x06","headerless")[0],b"ABCD\0\0")
        for p,mode in [(IPS,"auto"),(IPS,"headered"),(IPS[:-1],"headerless"),(IPS+b"x","headerless"),
                       (b"PATCH\x00\x00\x01\x00\x00\x00\x00XEOF","headerless")]:
            with self.assertRaises(Invalid):ips(BASE,p,mode)
    def test_overlap(self):
        second=b"PATCH\x00\x00\x01\x00\x01YEOF"
        p=copy.deepcopy(PROFILE)
        p["stages"][1]=stage("Test/Second.ips","ips",second,MID,b"AYCD")
        v=validate(p,BASE,{PATH1:IPS,"Test/Second.ips":second})
        self.assertIn({"stage":2,"code":"IPS_OVERLAP"},v["warnings"])
    def test_header(self):
        p=copy.deepcopy(PROFILE);base=b"A"*1024
        patch=b"PATCH\x00\x02\x01\x00\x01XEOF"
        p["base"].update(copier_header=512,identity=identity(base))
        p["stages"]=[stage(PATH1,"ips",patch,base,b"AX"+b"A"*1022,"headered")]
        self.assertEqual(validate(p,b"H"*512+base,{PATH1:patch})["final"],identity(b"AX"+b"A"*1022))
    def test_path(self):
        for path in ("../a.ips","a//b.ips","a/../b.ips","sd2snes/a.ips","/a.ips","a/b?.ips"):
            with self.assertRaises(Invalid):canonical_path(path)
    def test_limits(self):
        p=copy.deepcopy(PROFILE);p["stages"]=[] 
        with self.assertRaisesRegex(Invalid,"STAGE_COUNT"):validate(p,BASE,FILES)
        p=copy.deepcopy(PROFILE);p["stages"]=[p["stages"][0]]*17
        with self.assertRaisesRegex(Invalid,"STAGE_COUNT"):validate(p,BASE,FILES)
        p=copy.deepcopy(PROFILE);p["stages"]=[p["stages"][0]]*2
        with self.assertRaisesRegex(Invalid,"DUPLICATE_PATCH"):validate(p,BASE,FILES)
if __name__=="__main__":unittest.main(verbosity=2)
