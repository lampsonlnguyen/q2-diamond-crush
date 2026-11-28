#include "original.h"
#include <assert.h>
#include <string.h>
enum { A=98,B=A+528+6*16,N=B+528+10*16 };
static uint8_t ro[N];
static uint32_t frame[375*320];
static void put16(unsigned i,unsigned n){ro[i]=(uint8_t)(n>>8);ro[i+1]=(uint8_t)n;}
static void put32(unsigned i,unsigned n){put16(i,n>>16);put16(i+2,n);}
static void bank(unsigned at,unsigned n,unsigned first){
 put16(at,16);put16(at+10,n);put16(at+12,0x1000);
 for(unsigned i=0;i<n;i++){
  unsigned e=at+528+12*i,p=at+528+12*n+4*i;
  put16(e,first+i);put16(e+2,1);put16(e+4,1);put16(e+6,256);put16(e+8,2);put16(e+10,2);
  ro[p]=0;ro[p+1]=1;ro[p+2]=0xff;ro[p+3]=0x12;
 }
}
int main(void){
 memcpy(ro+60,"RESOpRES",8);put16(76,2);
 memcpy(ro+78,"aBST",4);put16(82,1);put32(84,A);
 memcpy(ro+88,"aBST",4);put16(92,12);put32(94,B);
 bank(A,6,162);bank(B,10,169);
 assert(original_load(ro,N));assert(original_ready());assert(original_pixel_bytes()==64);
 original_message(frame,10,20,162,256);assert(frame[20*375+10]==0xff1122u);
 original_number(frame,20,30,0,256);assert(frame[30*375+19]==0xff1122u);
 assert(!original_load(ro,N-1));assert(!original_ready()&&!original_pixel_bytes());
 assert(original_load(ro,N));original_unload();original_unload();assert(!original_ready()&&!original_pixel_bytes());
 return 0;
}
