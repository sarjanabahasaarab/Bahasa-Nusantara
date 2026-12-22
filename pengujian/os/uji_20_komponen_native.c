#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../../src/runtime/os/components/01-boot-chain.h"
#include "../../src/runtime/os/components/02-kernel-contract.h"
#include "../../src/runtime/os/components/03-memory-range.h"
#include "../../src/runtime/os/components/04-scheduler.h"
#include "../../src/runtime/os/components/05-interrupt-gate.h"
#include "../../src/runtime/os/components/06-pci-resource.h"
#include "../../src/runtime/os/components/07-driver-match.h"
#include "../../src/runtime/os/components/08-block-range.h"
#include "../../src/runtime/os/components/09-filesystem-path.h"
#include "../../src/runtime/os/components/10-framebuffer.h"
#include "../../src/runtime/os/components/11-hid-key.h"
#include "../../src/runtime/os/network/ipv4.h"
#include "../../src/runtime/os/components/13-audio-pcm.h"
#include "../../src/runtime/os/components/14-usb-descriptor.h"
#include "../../src/runtime/os/components/15-power-state.h"
#include "../../src/runtime/os/components/16-ipc-frame.h"
#include "../../src/runtime/os/components/17-capability.h"
#include "../../src/runtime/os/components/18-app-manifest.h"
#include "../../src/runtime/os/components/19-gpt-partition.h"
#include "../../src/runtime/os/components/20-release-manifest.h"

static void test_01(void){const uint8_t b[]={2,0,0,0,8,0,0,0};nus_boot_tag t;assert(nus_boot_tag_at(b,sizeof b,0,&t)==NUS_BOOT_OK&&t.type==2);assert(nus_boot_tag_at(b,7,0,&t)==NUS_BOOT_TRUNCATED);}
static void test_02(void){nus_kernel_handoff h={0x1010,0x1000,0x1000,0x3000,0x1000,64};assert(nus_kernel_handoff_validate(&h)==NUS_KERNEL_OK);h.entry=0x5000;assert(nus_kernel_handoff_validate(&h)==NUS_KERNEL_INVALID);}
static void test_03(void){nus_memory_range a={0x1000,0x1000},b={0x1800,0x100};assert(nus_memory_range_contains(a,b));assert(nus_memory_ranges_overlap(a,b));b.base=0x3000;assert(!nus_memory_ranges_overlap(a,b));}
static void test_04(void){nus_scheduler s;uint32_t id=0;nus_sched_init(&s);assert(nus_sched_next(&s,&id)==NUS_SCHED_EMPTY);assert(nus_sched_add(&s,(nus_sched_task){1,2,1})==NUS_SCHED_OK);assert(nus_sched_add(&s,(nus_sched_task){2,5,1})==NUS_SCHED_OK);assert(nus_sched_add(&s,(nus_sched_task){3,5,1})==NUS_SCHED_OK);assert(nus_sched_add(&s,(nus_sched_task){4,5,1})==NUS_SCHED_OK);assert(nus_sched_add(&s,(nus_sched_task){2,1,1})==NUS_SCHED_INVALID);assert(nus_sched_next(&s,&id)==NUS_SCHED_OK&&id==2);assert(nus_sched_next(&s,&id)==NUS_SCHED_OK&&id==3);assert(nus_sched_set_runnable(&s,3,0)==NUS_SCHED_OK);assert(nus_sched_next(&s,&id)==NUS_SCHED_OK&&id==4);assert(nus_sched_next(&s,&id)==NUS_SCHED_OK&&id==2);assert(nus_sched_set_runnable(&s,2,0)==NUS_SCHED_OK);assert(nus_sched_set_runnable(&s,4,0)==NUS_SCHED_OK);assert(nus_sched_next(&s,&id)==NUS_SCHED_OK&&id==1);assert(nus_sched_set_runnable(&s,1,0)==NUS_SCHED_OK);assert(nus_sched_next(&s,&id)==NUS_SCHED_EMPTY);}
static void test_05(void){nus_idt_gate64 g;assert(nus_idt_gate_build(&g,0x123456789ABC,8,0,0));assert(g.offset_high==0x1234u&&g.selector==8);assert(!nus_idt_gate_build(&g,0,8,0,0));}
static void test_06(void){nus_pci_resource a={0x1000,0x100,0,0},b={0x1080,0x100,0,0};assert(nus_pci_resource_valid(a));assert(nus_pci_resources_conflict(a,b));}
static void test_07(void){nus_driver_id d={0x1234,0x5678,0,0,0};nus_pci_identity p={0x1234,0x5678,0,0};assert(nus_driver_id_matches(d,p));p.device++;assert(!nus_driver_id_matches(d,p));}
static void test_08(void){assert(nus_block_request_validate((nus_block_request){10,5},15)==NUS_BLOCK_OK);assert(nus_block_request_validate((nus_block_request){10,6},15)==NUS_BLOCK_OUT_OF_RANGE);}
static void test_09(void){assert(nus_fs_path_validate("/usr/bin",8,255)==NUS_PATH_OK);assert(nus_fs_path_validate("/a/../b",7,255)==NUS_PATH_TRAVERSAL);}
static void test_10(void){assert(nus_framebuffer_validate((nus_framebuffer){0x1000,640,480,2560,4},2560u*480u));assert(!nus_framebuffer_validate((nus_framebuffer){0x1000,640,480,100,4},2560u*480u));}
static void test_11(void){assert(nus_hid_key_event_valid((nus_hid_key_event){2,4,1}));assert(!nus_hid_key_event_valid((nus_hid_key_event){0,255,1}));}
static void test_12(void){const uint8_t f[14]={0,1,2,3,4,5,6,7,8,9,10,11,8,0};nus_eth_frame e;assert(nus_net_parse_ethernet(f,sizeof f,&e)==NUS_NET_OK&&e.ether_type==0x0800u);}
static void test_13(void){assert(nus_pcm_format_validate((nus_pcm_format){48000,2,16,4096}));assert(!nus_pcm_format_validate((nus_pcm_format){48000,2,12,4096}));}
static void test_14(void){const uint8_t d[]={4,3,0,0};nus_usb_descriptor x;assert(nus_usb_descriptor_read(d,sizeof d,&x)&&x.type==3);assert(!nus_usb_descriptor_read(d,1,&x));}
static void test_15(void){assert(nus_power_transition_valid(NUS_POWER_RUNNING,NUS_POWER_SUSPENDING));assert(!nus_power_transition_valid(NUS_POWER_HALTED,NUS_POWER_RUNNING));}
static void test_16(void){nus_ipc_frame_header h={1,2,16,9};assert(nus_ipc_frame_validate(&h,16,1024)==NUS_IPC_FRAME_OK);assert(nus_ipc_frame_validate(&h,8,1024)==NUS_IPC_FRAME_TRUNCATED);}
static void test_17(void){nus_capability c={1,2,7,3};assert(nus_capability_authorizes(&c,1,2,3,3));assert(!nus_capability_authorizes(&c,1,2,8,3));}
static void test_18(void){nus_app_manifest m={"nusantara.editor",16,1,0,0};assert(nus_app_manifest_validate(&m));m.identifier="../evil";m.identifier_length=7;assert(!nus_app_manifest_validate(&m));}
static void test_19(void){nus_gpt_partition_range a={2048,4095},b={4096,8191};assert(nus_gpt_partition_range_valid(a,10000));assert(!nus_gpt_partition_ranges_overlap(a,b));}
static void test_20(void){
 static const uint8_t abc_digest[32]={
  0xbau,0x78u,0x16u,0xbfu,0x8fu,0x01u,0xcfu,0xeau,0x41u,0x41u,0x40u,0xdeu,0x5du,0xaeu,0x22u,0x23u,
  0xb0u,0x03u,0x61u,0xa3u,0x96u,0x17u,0x7au,0x9cu,0xb4u,0x10u,0xffu,0x61u,0xf2u,0x00u,0x15u,0xadu
 };
 nus_release_manifest m={"1.0.0",5,"x86_64",6,{0}};
 memcpy(m.sha256,abc_digest,sizeof abc_digest);
 assert(nus_release_manifest_validate(&m));
 assert(nus_release_manifest_verify_payload(&m,"abc",3u));
 assert(!nus_release_manifest_verify_payload(&m,"abd",3u));
 assert(!nus_release_manifest_verify_payload(&m,NULL,1u));
 m.sha256[0]=0u;assert(!nus_release_manifest_validate(&m));
 assert(nus_release_manifest_verify_payload(&m,NULL,0u)==0);
}

/* Boundary and malformed-input regression coverage for all standalone contracts. */
static void test_boundaries(void) {
    const uint8_t short_tag[] = {1,0,0,0,7,0,0,0};
    nus_boot_tag tag;
    assert(nus_boot_tag_at(NULL, 8u, 0u, &tag) == NUS_BOOT_INVALID);
    assert(nus_boot_tag_at(short_tag, sizeof short_tag, 0u, &tag) == NUS_BOOT_MALFORMED);
    assert(nus_boot_tag_at(short_tag, sizeof short_tag, sizeof short_tag, &tag) == NUS_BOOT_TRUNCATED);

    nus_kernel_handoff handoff = {0x1011u,0x1000u,0x1000u,0x3000u,0x1000u,64u};
    assert(nus_kernel_handoff_validate(&handoff) == NUS_KERNEL_INVALID);
    handoff.entry = 0x1010u; handoff.stack_start = 0x1800u;
    assert(nus_kernel_handoff_validate(&handoff) == NUS_KERNEL_INVALID);
    handoff.stack_start = UINT64_MAX - 7u; handoff.stack_size = 16u;
    assert(nus_kernel_handoff_validate(&handoff) == NUS_KERNEL_OVERFLOW);

    assert(!nus_memory_range_valid((nus_memory_range){0u,0u}));
    assert(!nus_memory_range_valid((nus_memory_range){UINT64_MAX-3u,8u}));
    assert(nus_memory_range_contains((nus_memory_range){0x1000u,0x1000u},
                                     (nus_memory_range){0x2000u,1u}));

    nus_idt_gate64 gate;
    assert(!nus_idt_gate_build(&gate, 0x1000u, 8u, 8u, 0u));
    assert(!nus_idt_gate_build(&gate, 0x1000u, 8u, 0u, 4u));

    assert(!nus_pci_resource_valid((nus_pci_resource){0x1000u,0u,0u,0u}));
    assert(!nus_pci_resource_valid((nus_pci_resource){UINT64_MAX-3u,8u,0u,0u}));

    assert(nus_block_request_validate((nus_block_request){10u,0u},15u) == NUS_BLOCK_INVALID);
    assert(nus_block_request_validate((nus_block_request){15u,1u},15u) == NUS_BLOCK_OUT_OF_RANGE);

    assert(nus_fs_path_validate("relative",8u,255u) == NUS_PATH_INVALID);
    assert(nus_fs_path_validate("/a//b",5u,255u) == NUS_PATH_INVALID);
    assert(nus_fs_path_validate("/a/../b",7u,255u) == NUS_PATH_TRAVERSAL);

    assert(!nus_framebuffer_validate((nus_framebuffer){0x1000u,10u,10u,40u,1u},400u));
    assert(!nus_framebuffer_validate((nus_framebuffer){0x1000u,10u,10u,40u,4u},399u));

    assert(!nus_hid_key_event_valid((nus_hid_key_event){2u,4u,1u}));
    assert(!nus_hid_key_event_valid((nus_hid_key_event){1u,0x66u,0u}));

    assert(!nus_pcm_format_validate((nus_pcm_format){7999u,2u,16u,4096u}));
    assert(!nus_pcm_format_validate((nus_pcm_format){48000u,0u,16u,4096u}));

    const uint8_t bad_usb[] = {1u,3u};
    nus_usb_descriptor descriptor;
    assert(!nus_usb_descriptor_read(bad_usb,sizeof bad_usb,&descriptor));

    nus_ipc_frame_header ipc = {1u,2u,1025u,9u};
    assert(nus_ipc_frame_validate(&ipc,1025u,1024u) == NUS_IPC_FRAME_TOO_LARGE);

    nus_capability cap = {1u,2u,7u,3u};
    assert(!nus_capability_authorizes(&cap,1u,2u,3u,4u));

    nus_app_manifest app = {"valid.app",9u,1u,0u,0u};
    assert(nus_app_manifest_validate(&app));
    app.abi_major = 0u;
    assert(!nus_app_manifest_validate(&app));

    assert(!nus_gpt_partition_range_valid((nus_gpt_partition_range){4095u,4096u},4096u));
    assert(nus_gpt_partition_ranges_overlap((nus_gpt_partition_range){10u,20u},
                                            (nus_gpt_partition_range){20u,30u}));

    nus_release_manifest release = {"1.0.0",5u,"x86_64",6u,{0}};
    assert(!nus_release_manifest_validate(&release));
    release.sha256[0] = 1u;
    release.version = "../1"; release.version_length = 4u;
    assert(!nus_release_manifest_validate(&release));
}

int main(void){
 test_01();test_02();test_03();test_04();test_05();test_06();test_07();test_08();test_09();test_10();
 test_11();test_12();test_13();test_14();test_15();test_16();test_17();test_18();test_19();test_20();
 test_boundaries();
 puts("[LULUS] 20 komponen: validasi kontrak native mandiri.");
 return 0;
}
