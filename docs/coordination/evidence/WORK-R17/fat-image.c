/* Actual upstream FatFs and I1 wrapper atop a read-only host sector device. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ff.h"
#include "diskio.h"
#include "i1_storage.h"
#include "dirindex.h"

int sd_offload,ff_sd_offload,sd_offload_partial;
uint16_t sd_offload_partial_start,sd_offload_partial_end;
static FILE *image;
static unsigned reads,writes;
static int fail_reads;

int dirindex_find(const char *path,uint32_t *cluster,uint32_t *size){
 (void)path;(void)cluster;(void)size;return -1;
}
DWORD get_fattime(void){return 0;}
DSTATUS disk_status(BYTE drv){return drv?STA_NOINIT:0;}
DSTATUS disk_initialize(BYTE drv){return disk_status(drv);}
DRESULT disk_read(BYTE drv,BYTE *buf,DWORD sector,UINT count){
 assert(!drv&&count&&!sd_offload);
 reads++;
 if(fail_reads)return RES_ERROR;
 if(fseek(image,(long)sector*512,SEEK_SET)||fread(buf,512,count,image)!=count)return RES_ERROR;
 return RES_OK;
}
DRESULT disk_write(BYTE drv,const BYTE *buf,DWORD sector,UINT count){
 (void)drv;(void)buf;(void)sector;(void)count;writes++;return RES_WRPRT;
}
DRESULT disk_ioctl(BYTE drv,BYTE cmd,void *out){
 (void)out;return !drv&&cmd==CTRL_SYNC?RES_OK:RES_PARERR;
}
int main(int argc,char **argv){
 static FATFS fs;
 uint32_t size;
 uint8_t bytes[564],expected[564];
 assert(argc==4);
 image=fopen(argv[1],"rb");assert(image);
 assert(f_mount(&fs,"0:",1)==FR_OK);
 int status=i1_storage_open(&size);
 if(!strcmp(argv[3],"dirty")){
  assert(status==5);
 }else if(!strcmp(argv[3],"crowded")){
  assert(status==0);
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/Alfa.sfc")==LM_STAT_IO);
 }else{
  assert(status==0&&size==sizeof bytes);
  FILE *fixture=fopen(argv[2],"rb");assert(fixture);
  assert(fread(expected,1,sizeof expected,fixture)==sizeof expected);fclose(fixture);
  assert(i1_storage_read(NULL,512,bytes+512,52)==52);
  assert(i1_storage_read(NULL,0,bytes,512)==512&&!memcmp(bytes,expected,sizeof bytes));
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/Alfa.sfc")==LM_PRESENT);
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/Caf\xe9.sfc")==LM_PRESENT);
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/ALFA.SFC")==LM_MISSING);
  assert(i1_storage_stat(NULL,(const uint8_t*)"i1/Alfa.sfc")==LM_MISSING);
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/PLAIN.SFC")==LM_PRESENT);
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/plain.sfc")==LM_MISSING);
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/Nested Folder/Inner.sfc")==LM_PRESENT);
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/NESTED~1/Inner.sfc")==LM_MISSING);
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/Nested Folder")==LM_MISSING);
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/PLAIN.SFC/Inner.sfc")==LM_MISSING);
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/../Alfa.sfc")==LM_STAT_IO);
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1//Alfa.sfc")==LM_STAT_IO);
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/Caf\x81.sfc")==LM_STAT_IO);
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/JAPANE~1.SFC")==LM_MISSING);
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/Missing.sfc")==LM_MISSING);
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/A/B/C/D")==LM_STAT_IO);
 }
 if(!strcmp(argv[3],"clean")){
  fail_reads=1;
  assert(i1_storage_stat(NULL,(const uint8_t*)"I1/Nested Folder/Inner.sfc")==LM_STAT_IO);
 }
 i1_storage_close();i1_storage_close();
 assert(reads&&!writes&&!fclose(image));
 printf("PASS actual FatFs on %s FAT image: %u sector reads, 0 writes\n",argv[3],reads);
}
