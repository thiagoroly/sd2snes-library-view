"""Replay independent frozen requests against the patched core."""
import json
import pathlib
import sys

root = pathlib.Path(sys.argv[1])
main = json.loads((root / "WORK-R08/golden-chain.json").read_text())
ten = json.loads((root / "UI-R13/ten-golden.json").read_text())
print(r'''
#include <stdio.h>
#include "bramdiag_core.h"
static unsigned failed, crc_frames, negatives;
static void probe(const diag_state *s, const uint8_t *in) {
    diag_state copy, before;
    memcpy(&copy, s, sizeof copy);
    memcpy(&before, s, sizeof before);
    uint8_t out[12], sentinel[12];
    memset(sentinel, 0xa7, sizeof sentinel);
    memcpy(out, sentinel, sizeof out);
    negatives++;
    if (diag_exchange(&copy,in,out)!=D_BAD ||
        memcmp(&copy,&before,sizeof copy) || memcmp(out,sentinel,12)) {
        printf("negative changed state or output opcode=%02x seq=%u\n",in[0],in[1]);
        failed++;
    }
}
static void frame(diag_state *s, const uint8_t *in, const uint8_t *want, unsigned n) {
    uint8_t out[12], sentinel[12], bad[12];
    memcpy(bad,in,12);
    bad[1]^=0x80;
    probe(s,bad);
    memcpy(bad,in,12);
    bad[0]=0xff;
    probe(s,bad);
    if (in[0]==0x17 || in[0]==0x19) {
        memcpy(bad,in,12);
        bad[4]^=1;
        probe(s,bad);
        memcpy(bad,in,12);
        bad[8]^=1;
        probe(s,bad);
    }
    memset(sentinel,0xa7,sizeof sentinel);
    memcpy(out,sentinel,sizeof out);
    int result=diag_exchange(s,in,out);
    if (result!=(want?D_REPLY:D_FENCE) || memcmp(out,want?want:sentinel,12) ||
        (want && !s->live) || (!want && (s->live || s->phase!=5)) ||
        (in[0]==0x17 && (!s->aborted || s->phase!=5))) {
        printf("frame %u opcode %02x result %d got ",n,in[0],result);
        for(unsigned j=0;j<12;j++)printf("%02x",out[j]);
        puts("");
        failed++;
    }
    if(!want)probe(s,in);
    if(in[0]==0x16 && s->closed) {
        memcpy(bad,in,12);
        bad[0]=0x17;
        bad[1]=s->seq;
        bad[2]=bad[3]=0;
        probe(s,bad);
    }
}
static void completion(const diag_state *s, const uint8_t *want, unsigned n) {
    crc_frames++;
    if(s->total!=n || s->phase!=2){
        puts("completion length or phase mismatch");
        failed++;
        return;
    }
    for(unsigned j=0;j<n;j++) {
        if(dbyte(s,j)!=want[j]) {
            printf("completion byte %u got %02x expected %02x\n",j,dbyte(s,j),want[j]);
            failed++;
            break;
        }
    }
}
''')
def lit(value):
    return "(const uint8_t[]){" + ",".join(map(str, bytes.fromhex(value))) + "}"

print("int main(void) {")
for label, events in [("main",main["chain"]), *main["abort_cases"].items(), ("TEN",ten["chain"])]:
    print("{diag_state s={0}; unsigned previous=failed;")
    n = 0
    for event in events:
        if "completion" in event:
            raw=event["completion"]
            print(f"completion(&s,{lit(raw)},{len(bytes.fromhex(raw))});")
        else:
            n+=1
            reply=lit(event["reply"]) if event["reply"] else "NULL"
            print(f"frame(&s,{lit(event['request'])},{reply},{n});")
    print(f'printf("{label}: {n} exchanges, %u errors\\n",failed-previous);}}')
print('printf("completions=%u negative probes=%u errors=%u\\n",crc_frames,negatives,failed); return failed!=0;}')
