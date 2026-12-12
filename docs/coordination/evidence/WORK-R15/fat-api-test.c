/* Exercise the target storage wrapper against controlled FatFs call results. */
#include "ff.h"
#include "i1_storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static FRESULT marker=FR_NO_FILE, index_result=FR_OK;
static unsigned short_read, closes, seeks;
FRESULT f_stat(const TCHAR *path,FILINFO *info){
 if(!strcmp(path,"0:/sd2snes/library.dirty")){assert(!info);return marker;}
 assert(info&&info->lfsize==256);
 if(!strcmp(path,"0:/I1")){strcpy(info->lfname,"I1");info->fattrib=AM_DIR;return FR_OK;}
 if(!strcmp(path,"0:/I1/Caf\xe9.sfc")||!strcmp(path,"0:/I1/CAFE~1.SFC")){
   strcpy(info->lfname,"Caf\xe9.sfc");info->fattrib=0;return FR_OK;
 }
 if(!strcmp(path,"0:/I1/Error.sfc"))return FR_DISK_ERR;
 return FR_NO_FILE;
}
FRESULT f_open(FIL *f,const TCHAR *path,BYTE mode){
 assert(!strcmp(path,"0:/sd2snes/library.idx")&&mode==FA_READ);
 f->fsize=564;return index_result;
}
FRESULT f_close(FIL *f){assert(f->fsize==564);closes++;return FR_OK;}
FRESULT f_lseek(FIL *f,DWORD offset){assert(offset<=f->fsize);seeks++;return FR_OK;}
FRESULT f_read(FIL *f,void *buffer,UINT size,UINT *got){
 (void)f;memset(buffer,0x12,size);*got=size-short_read;return FR_OK;
}
int main(void){
 uint32_t size;uint8_t b[512];
 marker=FR_OK;assert(i1_storage_open(&size)==5);
 marker=FR_DISK_ERR;assert(i1_storage_open(&size)==6);
 marker=FR_NO_FILE;index_result=FR_NO_FILE;assert(i1_storage_open(&size)==4);
 index_result=FR_OK;assert(!i1_storage_open(&size)&&size==564);
 assert(i1_storage_read(NULL,0,b,512)==512&&seeks==1);
 assert(!i1_storage_read(NULL,563,b,2)&&seeks==1);
 short_read=1;assert(!i1_storage_read(NULL,0,b,512)&&seeks==2);
 assert(i1_storage_stat(NULL,(const uint8_t*)"I1/Caf\xe9.sfc")==LM_PRESENT);
 assert(i1_storage_stat(NULL,(const uint8_t*)"I1/CAFE~1.SFC")==LM_MISSING);
 assert(i1_storage_stat(NULL,(const uint8_t*)"I1/Error.sfc")==LM_STAT_IO);
 assert(i1_storage_stat(NULL,(const uint8_t*)"I1/../Caf\xe9.sfc")==LM_STAT_IO);
 i1_storage_close();i1_storage_close();
 assert(closes==1&&!i1_storage_read(NULL,0,b,512)&&seeks==2);
 puts("PASS read-only FatFs API stub: dirty/missing/IO, exact and short reads, CP1252, alias, traversal, close once");
}
