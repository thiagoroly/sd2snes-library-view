#include "ff.h"
#include "i1_storage.h"
#include <string.h>

#if _LFN_UNICODE || !_USE_LFN || _CODE_PAGE != 1252
#error I1 requires byte-oriented CP1252 FatFs with LFN support
#endif

static FIL index_file;
static int opened;

static int missing(FRESULT result){
 return result==FR_NO_FILE||result==FR_NO_PATH;
}

int i1_storage_open(uint32_t *size){
 if(opened)return 6;
 FRESULT result=f_stat("0:/sd2snes/library.dirty",NULL);
 if(result==FR_OK)return 5;
 if(!missing(result))return 6;
 result=f_open(&index_file,"0:/sd2snes/library.idx",FA_READ);
 if(result!=FR_OK)return missing(result)?4:6;
 opened=1;
 *size=f_size(&index_file);
 return 0;
}

size_t i1_storage_read(void *ctx,uint32_t offset,void *buf,size_t size){
 (void)ctx;
 UINT count=0;
 if(!opened||size>512||offset>f_size(&index_file)||
     size>f_size(&index_file)-offset)return 0;
 if(f_lseek(&index_file,offset)!=FR_OK||f_read(&index_file,buf,(UINT)size,&count)!=FR_OK)return 0;
 return count==size?size:0;
}

/* Canonical identity comes from enumeration, never lookup's matched alias.
 * FatFs R0.11 f_readdir leaves lfn_idx == 0xffff for SFN-only entries;
 * a present but unconvertible LFN must not fall back to fname. */
static int exact_component(const char *p,size_t n){
 if(!n||n>255||p[n-1]=='.'||p[n-1]==' ')return 0;
 for(size_t i=0;i<n;i++){
  unsigned c=(unsigned char)p[i];
  if(c<32||c==127||c==0x81||c==0x8d||c==0x8f||c==0x90||c==0x9d||strchr("\\/:<>\"|?*",(int)c))return 0;
  WCHAR w=ff_convert((WCHAR)c,1);
  if(!w||ff_convert(w,0)!=c)return 0;
 }
 return 1;
}

enum lm_availability i1_storage_stat(void *ctx,const uint8_t *path){
 (void)ctx;
 char absolute[259]="0:/",name[256];
 const char *relative=(const char *)path;
 size_t len=0;
 if(!opened||!relative)return LM_STAT_IO;
 while(len<256&&relative[len])len++;
 if(!len||len>255)return LM_STAT_IO;
 /* Validate all components before any directory lookup. */
 for(size_t a=0,i=0;i<=len;i++){
  if(relative[i]&&relative[i]!='/')continue;
  if(!exact_component(relative+a,i-a))return LM_STAT_IO;
  a=i+1;
 }
 memcpy(absolute+3,relative,len+1);
 char *component=absolute+3;
 for(char *end=component;;end++){
  if(*end&&*end!='/')continue;
  char separator=*end;
  /* Parent path has already been verified, byte for byte. */
  char *parent_end=component==absolute+3?component:component-1;
  char saved=*parent_end;
  *parent_end=0;
  DIR dir;
  FRESULT z=f_opendir(&dir,absolute);
  *parent_end=saved;
  if(z!=FR_OK)return missing(z)?LM_MISSING:LM_STAT_IO;
  enum lm_availability found=LM_MISSING;
  unsigned matches=0;
  for(;;){
   FILINFO info={.lfname=name,.lfsize=sizeof name};
   name[0]=0;
   z=f_readdir(&dir,&info);
   if(z!=FR_OK){found=LM_STAT_IO;break;}
   if(!info.fname[0])break;
   if(info.fattrib&AM_VOL)continue;
   /* A valid LFN that cannot be represented must remain invisible,
    * even if its short alias is a perfectly valid CP1252 string. */
   const char *canonical=dir.lfn_idx==0xffff?info.fname:name;
   size_t n=strlen(canonical);
   if(!n||!exact_component(canonical,n)||n!=(size_t)(end-component)||
      memcmp(canonical,component,n))continue;
   if(++matches>1){found=LM_STAT_IO;break;}
   found=((info.fattrib&AM_DIR)!=0)==(separator!=0)?LM_PRESENT:LM_MISSING;
  }
  if(f_closedir(&dir)!=FR_OK)return LM_STAT_IO;
  if(found!=LM_PRESENT||!separator)return found;
  component=end+1;
 }
}

void i1_storage_close(void){
 if(!opened)return;
 opened=0;
 (void)f_close(&index_file);
}
