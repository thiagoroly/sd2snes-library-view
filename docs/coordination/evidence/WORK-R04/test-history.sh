#!/usr/bin/env bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp "$1"/src/library_index.{c,h} "$tmp/"
cp "$2"/web/src/app/core/library-index.ts "$tmp/"
printf '#define CONFIG_MCU_H "mcu.h"\n' > "$tmp/config.h"
printf '#include <stdint.h>\n' > "$tmp/mcu.h"
cat > "$tmp/ff.h" <<'C'
#include <stdio.h>
#include <stdint.h>
typedef unsigned UINT;
typedef char TCHAR;
typedef struct { FILE *handle; uint32_t size; } FIL;
typedef struct { int fattrib; } FILINFO;
typedef int FRESULT;
enum { FR_OK, FR_NO_FILE, FR_NO_PATH, FR_IO, FA_READ, AM_DIR };
#define f_size(f) ((f)->size)
FRESULT f_open(FIL *, const TCHAR *, int);
FRESULT f_read(FIL *, void *, UINT, UINT *);
FRESULT f_lseek(FIL *, uint32_t);
void f_close(FIL *);
FRESULT f_stat(const TCHAR *, FILINFO *);
C
cat > "$tmp/probe.c" <<'C'
#include "config.h"
#include "library_index.h"
#include <assert.h>
static const char *fixture;
FRESULT f_open(FIL *f, const TCHAR *path, int flags) {
  (void)path; (void)flags;
  f->handle=fopen(fixture,"rb");
  if(!f->handle)return FR_NO_FILE;
  assert(fseek(f->handle,0,SEEK_END)==0);
  f->size=(uint32_t)ftell(f->handle);
  rewind(f->handle);
  return FR_OK;
}
FRESULT f_read(FIL *f, void *d, UINT n, UINT *got) {
  *got=fread(d,1,n,f->handle);
  return ferror(f->handle)?FR_IO:FR_OK;
}
FRESULT f_lseek(FIL *f,uint32_t p){return fseek(f->handle,p,SEEK_SET)?FR_IO:FR_OK;}
void f_close(FIL *f){fclose(f->handle);}
FRESULT f_stat(const TCHAR *p,FILINFO *i){(void)p;(void)i;return FR_NO_FILE;}
int main(int argc,char **argv){
  assert(argc==2);
  fixture=argv[1];
  library_index_t idx;
  int status=library_index_open_status(&idx);
  printf("C open=%d",status);
  if(status==LIBIDX_STATUS_OK){
    library_index_record_t r;
    int record=library_index_read_record(&idx,0,&r);
    printf(" record=%d",record);
    if(record){
      char path[4];
      int string=library_index_read_string(&idx,r.path_off,path,sizeof path);
      printf(" path=%d [%s] count=%u group=%u",string,path,idx.record_count,r.group_id);
    }
    library_index_close(&idx);
  }
  puts("");
}
C
gcc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie "$tmp/library_index.c" "$tmp/probe.c" -o "$tmp/probe"
node --experimental-transform-types --input-type=module - "$tmp" <<'JS'
import {writeFileSync} from 'node:fs';
import {pathToFileURL} from 'node:url';
const tmp=process.argv[2];
const {buildLibraryIndex,validateLibraryIndex}=await import(pathToFileURL(tmp+'/library-index.ts'));
const golden=buildLibraryIndex([{file:'Alpha.sfc',folder:'Games',title:'Alpha',gamedbId:'A',gamedbReleaseKind:'normal',gamedbReleaseRevision:0}]);
const variants={'golden':()=>{},'sentinel':(d,v)=>d[v.getUint32(24,true)]=65,'interior-offset':(d,v)=>v.setUint32(32,v.getUint32(32,true)+1,true),'unsupported-kind':d=>d[71]=3,'huge-count':(d,v)=>v.setUint32(16,0xffffffff,true)};
for (const [name,mutate] of Object.entries(variants)){
 const d=golden.slice();mutate(d,new DataView(d.buffer));
 writeFileSync(tmp+'/'+name,d);
 console.log(name,'TS validate='+validateLibraryIndex(d));
}
JS
for test in golden sentinel interior-offset unsupported-kind huge-count; do
 printf '%s ' "$test"
 "$tmp/probe" "$tmp/$test"
done
