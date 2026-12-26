#include "09-sha256.h"
#include <string.h>
static const uint32_t K[64]={
 0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
 0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
 0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
 0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
 0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
 0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
 0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
 0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u
};
static uint32_t rotr(uint32_t x,unsigned n){return (x>>n)|(x<<(32u-n));}
static uint32_t load32be(const uint8_t*p){return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|(uint32_t)p[3];}
static void store32be(uint8_t*p,uint32_t x){p[0]=(uint8_t)(x>>24);p[1]=(uint8_t)(x>>16);p[2]=(uint8_t)(x>>8);p[3]=(uint8_t)x;}
static void transform(nus_sha256_context*c,const uint8_t block[64]){
 uint32_t w[64],a,b,d,e,f,g,h,t1,t2,cc;
 for(unsigned i=0;i<16u;++i)w[i]=load32be(block+i*4u);
 for(unsigned i=16u;i<64u;++i){
  uint32_t s0=rotr(w[i-15u],7)^rotr(w[i-15u],18)^(w[i-15u]>>3);
  uint32_t s1=rotr(w[i-2u],17)^rotr(w[i-2u],19)^(w[i-2u]>>10);
  w[i]=w[i-16u]+s0+w[i-7u]+s1;
 }
 a=c->state[0];b=c->state[1];cc=c->state[2];d=c->state[3];
 e=c->state[4];f=c->state[5];g=c->state[6];h=c->state[7];
 for(unsigned i=0;i<64u;++i){
  uint32_t s1=rotr(e,6)^rotr(e,11)^rotr(e,25);
  uint32_t ch=(e&f)^(~e&g);
  t1=h+s1+ch+K[i]+w[i];
  uint32_t s0=rotr(a,2)^rotr(a,13)^rotr(a,22);
  uint32_t maj=(a&b)^(a&cc)^(b&cc);
  t2=s0+maj;h=g;g=f;f=e;e=d+t1;d=cc;cc=b;b=a;a=t1+t2;
 }
 c->state[0]+=a;c->state[1]+=b;c->state[2]+=cc;c->state[3]+=d;
 c->state[4]+=e;c->state[5]+=f;c->state[6]+=g;c->state[7]+=h;
 memset(w,0,sizeof w);
}
void nus_sha256_init(nus_sha256_context*c){
 if(!c)return;
 *c=(nus_sha256_context){0};
 c->state[0]=0x6a09e667u;c->state[1]=0xbb67ae85u;c->state[2]=0x3c6ef372u;c->state[3]=0xa54ff53au;
 c->state[4]=0x510e527fu;c->state[5]=0x9b05688cu;c->state[6]=0x1f83d9abu;c->state[7]=0x5be0cd19u;
}
int nus_sha256_update(nus_sha256_context*c,const void*data,size_t length){
 const uint8_t*p=(const uint8_t*)data;
 if(!c||(length!=0u&&!data)||length>UINT64_MAX-c->total_bytes)return -1;
 c->total_bytes+=(uint64_t)length;
 while(length!=0u){
  size_t take=64u-c->buffered;if(take>length)take=length;
  memcpy(c->buffer+c->buffered,p,take);c->buffered+=take;p+=take;length-=take;
  if(c->buffered==64u){transform(c,c->buffer);c->buffered=0u;}
 }
 return 0;
}
int nus_sha256_final(nus_sha256_context*c,uint8_t digest[32]){
 uint64_t bits;
 if(!c||!digest||c->total_bytes>UINT64_MAX/8u)return -1;
 bits=c->total_bytes*8u;
 c->buffer[c->buffered++]=0x80u;
 if(c->buffered>56u){memset(c->buffer+c->buffered,0,64u-c->buffered);transform(c,c->buffer);c->buffered=0u;}
 memset(c->buffer+c->buffered,0,56u-c->buffered);
 for(unsigned i=0;i<8u;++i)c->buffer[63u-i]=(uint8_t)(bits>>(i*8u));
 transform(c,c->buffer);
 for(unsigned i=0;i<8u;++i)store32be(digest+i*4u,c->state[i]);
 memset(c,0,sizeof(*c));return 0;
}
