#define main author_main
#include "test.c"
#undef main
int main(void){
 uint8_t local[sizeof g1];
 memcpy(local,g1,sizeof local);
 mem input={local,sizeof local,0};
 index_t ix=make(&input,100000);
 record row;
 uint8_t out[3]={0xa5,0x5a,0xa5}, unchanged[3]={0,0x5a,0xa5};
 CHECK(open_index(&ix)==OK);
 CHECK(get(&ix,0,&row)==OK);
 CHECK(safe_path(&ix,&row,out,sizeof out)==LIMIT);
 CHECK(memcmp(out,unchanged,sizeof out)==0);
 local[87]=0;
 ix=make(&input,100000);
 CHECK(open_index(&ix)==BAD);
 CHECK(get(&ix,0,&row)==BAD);
 printf("PASS %u independent parser and buffer checks\n",checks);
 return 0;
}
