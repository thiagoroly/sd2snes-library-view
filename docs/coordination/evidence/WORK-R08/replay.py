"""Generate a C runner from frozen UI-R11 literal events."""
import json
from pathlib import Path
import subprocess
import sys

fixture, codec_dir, output = map(Path, sys.argv[1:])
gold = json.loads(fixture.read_text())
def lit(hexstr):
    return "(const uint8_t[]){" + ",".join(map(str, bytes.fromhex(hexstr))) + "}"
src = ['#include "codec.c"', '''
static unsigned frames, mismatch, abort_delta, fences, negative_fail;
static void check(const char *label, bool success){
 printf("%s %s\n", success?"PASS":"GAP",label); if(!success)negative_fail++;
}
static bool send(Session*s,const uint8_t*i,uint8_t*o){
 return exchange(s,i,12,o,12,1,0x11223344,true);
}
/* Client abort acceptance: envelope plus independent token/source byte echo. */
static bool abort_reply_ok(const uint8_t*i,const uint8_t*o){
 return i[0]==ABORT&&o[0]==0xA5&&!memcmp(i+1,o+1,11);
}
static void golden(Session*s,const char*name,const uint8_t*i,const uint8_t*expected){
 uint8_t o[12];memset(o,0xA7,sizeof o);frames++;
 bool valid=send(s,i,o);
 bool ok=valid&&(expected?!memcmp(o,expected,12):!s->live&&!s->outstanding);
 if(valid&&i[0]==ABORT){
  uint8_t corrupt[12];
  check("ABORT client accepts full echo",abort_reply_ok(i,o));
  memcpy(corrupt,o,12);corrupt[4]^=1;
  check("ABORT client rejects wrong token echo",!abort_reply_ok(i,corrupt));
  memcpy(corrupt,o,12);corrupt[8]^=1;
  check("ABORT client rejects wrong source echo",!abort_reply_ok(i,corrupt));
 }
 if(!expected){for(unsigned j=0;j<12;j++)ok&=o[j]==0xA7; if(ok)fences++;}
 if(!ok){mismatch++;printf("GAP frame %u %s valid=%d got=",frames,name,valid);for(unsigned j=0;j<12;j++)printf("%02X",o[j]);puts("");
  if(expected&&valid&&i[0]==ABORT&&!memcmp(o,expected,4)&&!memcmp(o+4,i+4,8)&&zero(expected+4,8))abort_delta++;
 }else printf("PASS frame %u %s\n",frames,name);
}
static void invalid(Session*s,const uint8_t*i){
 uint8_t o[12],before[12];Session copy;memcpy(&copy,s,sizeof copy);memset(before,0xA7,12);memcpy(o,before,12);
 check("invalid request leaves state/output untouched",!send(s,i,o)&&!memcmp(o,before,12)&&!memcmp(s,&copy,sizeof copy));
}
static const uint8_t path[256]="/A/Mario.sfc";
static void restore_tests(Session *s){
 uint8_t other[256]="/B/Mario.sfc";
 check("restore wrong epoch",!restore_once(s,2,s->token,2,0x01020306,12,path,256));
 check("restore wrong token",!restore_once(s,1,1,2,0x01020306,12,path,256));
 check("restore wrong context",!restore_once(s,1,s->token,1,0x01020306,12,path,256));
 check("restore wrong source/CLOSE ticket",!restore_once(s,1,s->token,2,0x01020307,12,path,256));
 check("restore wrong ordinal",!restore_once(s,1,s->token,2,0x01020306,13,path,256));
 check("restore wrong path",!restore_once(s,1,s->token,2,0x01020306,12,other,256));
 check("restore correct",restore_once(s,1,s->token,2,0x01020306,12,path,256));
 check("restore replay",!restore_once(s,1,s->token,2,0x01020306,12,path,256));
}
'''.replace('\n"', '\\n"')]
def chain(label, events, diagnostic=None):
    src.append(f"static void {label}(void){{uint8_t slab[1370]={{0}};Session s={{0}};s.backing=slab;s.capacity=sizeof slab;")
    for n,event in enumerate(events):
        name=event["name"]
        if "completion" in event:
            raw=bytes.fromhex(event["completion"])
            ticket=int.from_bytes(raw[16:20],"little")
            if diagnostic=="close" and name=="CLOSE COMPLETE":
                raw=raw[:3]+bytes([5])+raw[4:]
            src.append(f'check("{label} {name}",complete(&s,1,{ticket},{lit(raw.hex())},{len(raw)}));')
            continue
        req=lit(event["request"])
        reply="NULL" if event["reply"] is None else lit(event["reply"])
        if label.startswith("abort_") and bytes.fromhex(event["request"])[0]==0x17:
            src.append(f'{{uint8_t bad[12];memcpy(bad,{req},12);puts("probe ABORT wrong token");bad[4]^=1;invalid(&s,bad);bad[4]^=1;puts("probe ABORT wrong source");bad[8]^=1;invalid(&s,bad);}}')
        if diagnostic:
            src.append(f'{{uint8_t o[12];check("{label} {n} accepted",send(&s,{req},o));}}')
        else:
            src.append(f'golden(&s,"{label} {name}",{req},{reply});')
        if label=="main_chain" and n==2:
            src.append(f'invalid(&s,{req});')
        if label.startswith("abort_") and bytes.fromhex(event["request"])[0]==0x17:
            src.append('uint8_t bad_fence[12]={FENCE};bad_fence[1]=s.seq;wr(bad_fence+4,s.token);wr(bad_fence+8,s.source^1u);invalid(&s,bad_fence);')
        if label=="abort_busy" and bytes.fromhex(event["request"])[0]==0x17:
            late=gold["negative_cases"][-1]["completion"]
            src.append(f'check("late after BUSY abort",!complete(&s,1,0x01020304,{lit(late)},{len(bytes.fromhex(late))}));')
    if label=="main_chain":
        src.append(f'invalid(&s,{lit(gold["negative_cases"][4]["request"])}); restore_tests(&s);')
    if diagnostic=="close":
        src.append('check("CLOSE error cannot restore",!restore_once(&s,1,s.token,2,0x01020306,12,path,256));')
    if diagnostic=="reuse":
        src.append('invalidate_stage(&s);memset(slab,0,sizeof slab);memcpy(slab,path,256);check("invalidate before backing reuse",!restore_once(&s,1,s.token,2,0x01020306,12,path,256));')
    src.append("}")
chain("main_chain",gold["chain"])
for name,events in gold["abort_cases"].items(): chain("abort_"+name,events)
chain("close_error",gold["chain"],"close")
chain("invalidate_reuse",gold["chain"],"reuse")
src.append('int main(void){main_chain();abort_idle();abort_partial();abort_busy();close_error();invalidate_reuse();')
for case in gold["negative_cases"][:3]:
    src.append(f'check("{case["name"]}",!accepted({lit(case["request"])},{lit(case["reply"])})||rd({lit(case["reply"])}+8)==0);')
src.append('check("semantic traversal",!path_ok((const uint8_t[256]){"/A/../B.sfc"},256));')
src.append('check("DOS and extension policy remains external",path_ok((const uint8_t[256]){"/CON.txt"},256));')
src.append('printf("frames=%u mismatches=%u abort_echo_delta=%u fences=%u negative_fail=%u\\n",frames,mismatch,abort_delta,fences,negative_fail);return mismatch||negative_fail||frames!=165;}')
c=output.with_suffix(".c")
c.write_text("\n".join(src))
cmd=["gcc","-std=c11","-Wall","-Wextra","-Werror","-pedantic","-fsanitize=address,undefined","-fno-sanitize-recover=all","-no-pie","-I"+str(codec_dir),str(c),"-o",str(output)]
print(*cmd,flush=True)
subprocess.run(cmd,check=True)
sys.exit(subprocess.run([output.resolve()]).returncode)
