#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/arch/x86_64/native-gdt-tss.h"
_Static_assert(sizeof(nus_x86_64_tss64)==NUS_X86_64_TSS_BYTES,"TSS64 must be exactly 104 bytes");
_Static_assert(offsetof(nus_x86_64_tss64,rsp0)==4u,"RSP0 hardware offset");
_Static_assert(offsetof(nus_x86_64_tss64,ist1)==36u,"IST1 hardware offset");
_Static_assert(offsetof(nus_x86_64_tss64,iomap_base)==102u,"I/O map hardware offset");
typedef struct fixture {unsigned gdts,tr;int fail_gdt,fail_tr;uint64_t base;uint16_t limit,selector;} fixture;
static int lg(void*c,uint64_t b,uint16_t l){fixture*f=c;f->gdts++;f->base=b;f->limit=l;return f->fail_gdt?-1:0;}
static int lt(void*c,uint16_t s){fixture*f=c;f->tr++;f->selector=s;return f->fail_tr?-1:0;}
int main(void){
 fixture f={0};nus_x86_64_gdt_tss_ops o={&f,lg,lt};nus_x86_64_native_gdt_tss s;
 memset(&s,0,sizeof(s));
 assert(nus_x86_64_native_gdt_tss_init(&s,&o,UINT64_C(0xffff800000001000),UINT64_C(0xffff800000002000))==0);
 assert(sizeof(s.tss)==104u&&s.gdt[0]==0u);
 assert(s.gdt[1]==UINT64_C(0x00af9a000000ffff));
 assert(((s.gdt[5]>>40)&255u)==0x89u);
 assert(nus_x86_64_native_gdt_tss_init(&s,&o,UINT64_C(0xffff800000003000),UINT64_C(0xffff800000004000))!=0);
 assert(s.gdt_address==UINT64_C(0xffff800000001000));
 assert(nus_x86_64_native_gdt_tss_set_rsp0(&s,UINT64_C(0xffff800000010000))==0);
 assert(nus_x86_64_native_gdt_tss_set_rsp0(&s,0x70000000u)!=0);
 assert(nus_x86_64_native_gdt_tss_set_ist(&s,1,UINT64_C(0xffff800000020000))==0);
 assert(nus_x86_64_native_gdt_tss_set_ist(&s,8,UINT64_C(0xffff800000020000))!=0);
 assert(nus_x86_64_native_gdt_tss_install(&s)==0);
 assert(f.gdts==1u&&f.tr==1u&&f.base==s.gdt_address&&f.limit==55u&&f.selector==0x28u&&s.installed);
 assert(nus_x86_64_native_gdt_tss_install(&s)!=0);
 assert(nus_x86_64_native_gdt_tss_set_ist(&s,1,UINT64_C(0xffff800000030000))!=0);
 assert(s.tss.ist1==UINT64_C(0xffff800000020000));
 assert(nus_x86_64_native_gdt_tss_set_rsp0(&s,UINT64_C(0xffff800000040000))==0);
 assert(s.tss.rsp0==UINT64_C(0xffff800000040000));
 assert(f.gdts==1u&&f.tr==1u);
 /* LGDT succeeds but LTR fails: the object must be fail-stop poisoned. */
 {
  fixture pf={0};nus_x86_64_gdt_tss_ops po={&pf,lg,lt};nus_x86_64_native_gdt_tss ps;
  memset(&ps,0,sizeof(ps));pf.fail_tr=1;
  assert(nus_x86_64_native_gdt_tss_init(&ps,&po,UINT64_C(0xffff800000005000),UINT64_C(0xffff800000006000))==0);
  assert(nus_x86_64_native_gdt_tss_set_rsp0(&ps,UINT64_C(0xffff800000070000))==0);
  assert(nus_x86_64_native_gdt_tss_install(&ps)!=0);
  assert(ps.installed==NUS_X86_64_GDT_TSS_PARTIAL_INSTALL);
  assert(pf.gdts==1u&&pf.tr==1u);
  pf.fail_tr=0;
  assert(nus_x86_64_native_gdt_tss_install(&ps)!=0);
  assert(pf.gdts==1u&&pf.tr==1u);
 }
 /* Even a failed LGDT callback has uncertain side effects; never retry it. */
 {
  fixture pf={0};nus_x86_64_gdt_tss_ops po={&pf,lg,lt};nus_x86_64_native_gdt_tss ps;
  memset(&ps,0,sizeof(ps));pf.fail_gdt=1;
  assert(nus_x86_64_native_gdt_tss_init(&ps,&po,UINT64_C(0xffff800000008000),UINT64_C(0xffff800000009000))==0);
  assert(nus_x86_64_native_gdt_tss_set_rsp0(&ps,UINT64_C(0xffff80000000a000))==0);
  assert(nus_x86_64_native_gdt_tss_install(&ps)!=0);
  assert(ps.installed==NUS_X86_64_GDT_TSS_PARTIAL_INSTALL);
  assert(pf.gdts==1u&&pf.tr==0u);
  pf.fail_gdt=0;
  assert(nus_x86_64_native_gdt_tss_install(&ps)!=0);
  assert(pf.gdts==1u&&pf.tr==0u);
 }
 return 0;
}
