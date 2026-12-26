#include "../package/Tb710fuInput/PogoMT.h"
#include <stdio.h>
#define CHECK(x) do { if (!(x)) return __LINE__; } while(0)
int main(){
 unsigned bits=0,size=0,num=0,depth=0,fingers=0;
 for(unsigned i=0;i<sizeof(pogoMtDescriptor);){
  unsigned tag=pogoMtDescriptor[i++], n=tag&3;
  CHECK(n<=2 && i+n<=sizeof(pogoMtDescriptor));
  unsigned v=n?pogoMtDescriptor[i]:0; i+=n;
  if(tag==0x75)size=v;
  if(tag==0x95)num=v;
  if(tag==0x81)bits+=size*num;
  if(tag==0xa1){depth++; if(v==2)fingers++;}
  if(tag==0xc0){CHECK(depth);depth--;}
 }
 CHECK(!depth && fingers==4 && bits==sizeof(PogoFrame)*8);
 PogoFrame last={},next={};
 int8_t id[4]={};int32_t x[4]={},y[4]={};
 unsigned rng=5;
 for(unsigned r=0;r<100000;r++){
  rng=1664525u*rng+1013904223u;
  unsigned n=(rng>>8)%5;
  for(unsigned j=0;j<n;j++){
   id[j]=((rng>>24)+j*((rng&1)?1:15))&15;
   x[j]=(rng+j)&65535;y[j]=65535-x[j];
  }
  CHECK(pogoEncode(last,next,n,id,x,y,r%4));
  CHECK(next.b[24]==n && next.b[25]==r%4);
  unsigned active=0;
  for(unsigned s=0;s<4;s++) active+=next.b[6*s]!=0;
  CHECK(active==n);
  for(unsigned j=0;j<n;j++){
   unsigned found=0;
   for(unsigned s=0;s<4;s++){
    const auto d=next.b+6*s;
    if(last.b[6*s] && last.b[6*s+1]==id[j]) CHECK(d[0] && d[1]==id[j]);
    if(d[0] && d[1]==id[j]){
     found++;CHECK(d[0]==7 && d[2]+256*d[3]==x[j] && d[4]+256*d[5]==y[j]);
    }
   }
   CHECK(found==1);
  }
  last=next;
 }
 id[1]=id[0];CHECK(!pogoEncode(last,next,2,id,x,y,0));
 CHECK(!pogoEncode(last,next,5,id,x,y,0));
 CHECK(!pogoEncode(last,next,1,nullptr,x,y,0));
 x[0]=-1;CHECK(!pogoEncode(last,next,1,id,x,y,0));
 CHECK(pogoEncode(last,next,0,nullptr,nullptr,nullptr,0));
 CHECK(!next.b[24] && !next.b[25]);
 puts("PASS 100000 frames, 4 slots, 208 bits, invalid inputs and release");
}
