/* D1 synthetic server. No FAT, PSRAM payload, module or native restore. */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
enum { D_BAD=0,D_REPLY=1,D_FENCE=2 };
typedef struct {
 uint8_t req[48],hdr[64],seq,phase,step,scenario;
 uint16_t offset,total;
 uint32_t source,context;
 bool live,closed,aborted;
} diag_state;
_Static_assert(sizeof(diag_state)<=256,"D1 state budget");
#define TOKEN UINT32_C(0x11223344)
#define NONCE UINT32_C(0x55667788)
static uint32_t dget(const uint8_t*p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void dput(uint8_t*p,uint32_t x){for(unsigned j=0;j<4;j++)p[j]=(uint8_t)(x>>(8*j));}
static bool dzero(const uint8_t*p,unsigned n){for(unsigned j=0;j<n;j++)if(p[j])return false;return true;}
static bool dq(const uint8_t*p,const char*q){unsigned n=(unsigned)strlen(q);return n<13&&!memcmp(p,q,n)&&dzero(p+n,13-n);}
static bool dcommit(diag_state*s){
 const uint8_t*q=s->req;uint32_t t=dget(q+8),ctx=dget(q+12),key=dget(q+20);
 unsigned op=q[0],count=0,type=3;
 if(dget(q+4)!=TOKEN||dget(q+24)!=NONCE||!t||t<=s->source||q[2]||dget(q+16)||!dzero(q+41,7))return false;
 if(!s->step){
  if(op!=1||q[1]!=10||q[3]||ctx||key)return false;
  if(dq(q+28,"Mario")&&t==0x01020304u)s->scenario=1;
  else if(dq(q+28,"D10"))s->scenario=2;
  else if(dq(q+28,"D0"))s->scenario=3;
  else return false;
 }
 if(s->scenario==1){
  static const uint8_t ops[]={1,2,3,5},limits[]={10,10,0,0},kinds[]={0,1,3,0};
  static const uint32_t contexts[]={0,0,2,2},keys[]={0,7,12,0};
  if(s->step>=4||op!=ops[s->step]||q[1]!=limits[s->step]||q[3]!=kinds[s->step]||ctx!=contexts[s->step]||key!=keys[s->step]||t!=0x01020304u+s->step||!dq(q+28,"Mario"))return false;
  s->context=s->step?2:1;
  if(op<=2){count=1;type=1;}else if(op==3)type=2;
 }else{
  if(!dq(q+28,s->scenario==2?"D10":"D0"))return false;
  if(op==1){if(s->step>=2||q[1]!=10||q[3]||ctx||key)return false;s->context++;count=s->scenario==2?10:0;type=1;}
  else if(op!=5||!s->step||ctx!=s->context||q[1]||q[3]||key)return false;
 }
 memset(s->hdr,0,64);s->hdr[0]='L';s->hdr[1]='B';s->hdr[2]=3;s->hdr[3]=3;s->hdr[4]=(uint8_t)op;s->hdr[5]=(uint8_t)count;s->hdr[6]=type==2?2:0;
 dput(s->hdr+8,TOKEN);dput(s->hdr+12,NONCE);dput(s->hdr+16,t);dput(s->hdr+20,s->context);dput(s->hdr+28,key);
 memset(s->hdr+32,255,8);dput(s->hdr+40,count);s->hdr[44]=q[3];s->hdr[45]=q[1];s->hdr[47]=(uint8_t)type;memcpy(s->hdr+48,q+28,13);
 s->source=t;s->total=(uint16_t)(64+(type==1?137*count:type==2?256:0));s->step++;return true;
}
static uint8_t dbyte(const diag_state*s,unsigned pos){
 if(pos<64)return s->hdr[pos];
 pos-=64;
 if(s->hdr[47]==2){static const char p[]="/A/Mario.sfc";return pos<sizeof p?(uint8_t)p[pos]:0;}
 unsigned row=pos/137,j=pos%137;
 if(s->scenario==1){
  if(j<5)return (uint8_t)"Mario"[j];
  if(j>=48&&j<51)return (uint8_t)"USA"[j-48];
  if(j==128)return 12;
  if(j==132)return s->hdr[4]==1?7:12;
  return j==136?(s->hdr[4]==1?1:3):0;
 }
 if(j<5)return (uint8_t)"Diag "[j];
 if(j==5)return '0';
 if(j==6)return (uint8_t)('0'+row);
 if(j>=48&&j<62)return (uint8_t)"Synthetic row "[j-48];
 if(j==62)return '0';
 if(j==63)return (uint8_t)('0'+row);
 if(j==128)return (uint8_t)row;
 if(j==132)return (uint8_t)(row+1);
 return j==136?1:0;
}
/* phases: 0 idle/consumed, 1 write, 2 BUSY, 3 terminal, 4 read, 5 fenced-ready */
static int diag_exchange(diag_state*s,const uint8_t*i,uint8_t*o){
 unsigned op=i[0],off=(unsigned)i[2]|(unsigned)i[3]<<8;
 if(!s->live){
  if(op!=0x10||s->step||s->aborted||s->closed||i[1]||off||dget(i+4)!=NONCE||memcmp(i+8,"LBR1",4))return D_BAD;
  s->live=true;s->seq=0;
 }else if(i[1]!=s->seq||op==0x10)return D_BAD;
 bool pair=dget(i+4)==TOKEN&&dget(i+8)==s->source;
 if(op==0x19){if(!pair||off||s->phase!=5)return D_BAD;s->live=false;return D_FENCE;}
 switch(op){
 case 0x10:break;
 case 0x11:if(s->phase||off||dget(i+4)!=TOKEN||dget(i+8)!=0x10030u)return D_BAD;s->phase=1;s->offset=0;break;
 case 0x12:if(s->phase!=1||off!=s->offset||off>=48)return D_BAD;memcpy(s->req+off,i+4,8);s->offset+=8;break;
 case 0x13:if(s->phase!=1||off!=48||s->offset!=48||dget(i+4)!=TOKEN||dget(i+8)!=dget(s->req+8)||!dcommit(s))return D_BAD;s->phase=2;break;
 case 0x18:if(!pair||off||(s->phase!=2&&s->phase!=3))return D_BAD;s->phase=3;break;
 case 0x14:if(!pair||off||s->phase!=3)return D_BAD;s->phase=4;s->offset=0;break;
 case 0x15:if(!pair||s->phase!=4||off!=s->offset||off>=s->total)return D_BAD;break;
 case 0x16:if(!pair||s->phase!=4||off!=s->total||s->offset!=s->total)return D_BAD;s->closed=s->hdr[4]==5;s->phase=s->closed?5:0;break;
 case 0x17:if(!pair||off||s->phase==5)return D_BAD;s->aborted=true;s->phase=5;break;
 default:return D_BAD;
 }
 memset(o,0,12);o[0]=0xa5;memcpy(o+1,i+1,3);
 switch(op){
 case 0x10:dput(o+4,NONCE);dput(o+8,TOKEN);break;
 case 0x11:case 0x16:case 0x17:memcpy(o+4,i+4,8);break;
 case 0x13:case 0x18:dput(o+4,s->source);o[8]=op==0x13?2:3;break;
 case 0x14:o[4]=(uint8_t)s->total;o[5]=(uint8_t)(s->total>>8);o[6]=s->hdr[47];dput(o+8,s->source);break;
 case 0x15:for(unsigned j=0;j<8&&s->offset<s->total;j++,s->offset++)o[4+j]=dbyte(s,s->offset);break;
 default:break;
 }
 s->seq++;return D_REPLY;
}
