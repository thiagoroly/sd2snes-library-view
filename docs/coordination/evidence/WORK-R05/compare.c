#define main author_main
#include "test.c"
#undef main
static void decode(const char *hex,uint8_t out[32]){
 size_t i=0;
 if(hex[0]!='-')for(;hex[2*i]&&hex[2*i+1]&&i<31;i++){
  unsigned value;
  if(sscanf(hex+2*i,"%2x",&value)!=1)abort();
  out[i]=(uint8_t)value;
 }
 out[i]=0;
}
int main(void){
 char a[63],b[63];uint8_t x[32],y[32];
 while(scanf("%62s %62s",a,b)==2){
  decode(a,x);decode(b,y);int result=title_cmp(x,y);
  printf("%d\n",(result>0)-(result<0));
 }
 return 0;
}
