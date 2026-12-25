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
#include "../../src/runtime/os/components/09-file-metadata.h"
#include "../../src/runtime/os/components/09-inode-table.h"
#include "../../src/runtime/os/components/09-directory-table.h"
#include "../../src/runtime/os/components/09-file-store.h"
#include "../../src/runtime/os/components/09-fs-superblock.h"
#include "../../src/runtime/os/components/09-block-bitmap.h"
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

typedef struct {
    uint8_t bytes[16u * 512u];
    int fail_read;
    int fail_write;
    int fail_flush;
    unsigned flushes;
} block_range_mock;
static int block_range_mock_read(void *context,uint64_t lba,uint32_t blocks,
                                 void *buffer,size_t buffer_bytes) {
    block_range_mock *mock=(block_range_mock *)context;
    size_t offset=(size_t)lba*512u,bytes=(size_t)blocks*512u;
    if(mock->fail_read||offset>sizeof mock->bytes||
       bytes>sizeof mock->bytes-offset||buffer_bytes<bytes)return -1;
    memcpy(buffer,mock->bytes+offset,bytes);return 0;
}
static int block_range_mock_write(void *context,uint64_t lba,uint32_t blocks,
                                  const void *buffer,size_t buffer_bytes) {
    block_range_mock *mock=(block_range_mock *)context;
    size_t offset=(size_t)lba*512u,bytes=(size_t)blocks*512u;
    if(mock->fail_write||offset>sizeof mock->bytes||
       bytes>sizeof mock->bytes-offset||buffer_bytes<bytes)return -1;
    memcpy(mock->bytes+offset,buffer,bytes);return 0;
}
static int block_range_mock_flush(void *context) {
    block_range_mock *mock=(block_range_mock *)context;
    ++mock->flushes;return mock->fail_flush?-1:0;
}
static void test_block_range_device(void) {
    block_range_mock mock={0};
    nus_block_range_device device={16u,512u,0u,&mock,
        block_range_mock_read,block_range_mock_write,block_range_mock_flush};
    uint8_t read_buffer[512],write_buffer[512];
    memset(mock.bytes+2u*512u,0x5Au,512u);
    memset(write_buffer,0xA5,sizeof write_buffer);
    assert(nus_block_range_device_validate(&device)==NUS_BLOCK_OK);
    assert(nus_block_range_device_read(&device,(nus_block_request){2u,1u},
        read_buffer,sizeof read_buffer)==NUS_BLOCK_OK);
    assert(read_buffer[0]==0x5Au&&read_buffer[511]==0x5Au);
    assert(nus_block_range_device_write(&device,(nus_block_request){3u,1u},
        write_buffer,sizeof write_buffer)==NUS_BLOCK_OK);
    assert(mock.bytes[3u*512u]==0xA5u);
    assert(nus_block_range_device_flush(&device)==NUS_BLOCK_OK&&mock.flushes==1u);
    assert(nus_block_range_device_read(&device,(nus_block_request){16u,1u},
        read_buffer,sizeof read_buffer)==NUS_BLOCK_OUT_OF_RANGE);
    assert(nus_block_range_device_read(&device,(nus_block_request){1u,1u},
        read_buffer,sizeof read_buffer-1u)==NUS_BLOCK_BUFFER_TOO_SMALL);
    mock.fail_read=1;
    assert(nus_block_range_device_read(&device,(nus_block_request){1u,1u},
        read_buffer,sizeof read_buffer)==NUS_BLOCK_IO_ERROR);
    mock.fail_read=0;mock.fail_write=1;
    assert(nus_block_range_device_write(&device,(nus_block_request){1u,1u},
        write_buffer,sizeof write_buffer)==NUS_BLOCK_IO_ERROR);
    mock.fail_write=0;mock.fail_flush=1;
    assert(nus_block_range_device_flush(&device)==NUS_BLOCK_IO_ERROR);
    device.read_only=1u;device.write=NULL;
    assert(nus_block_range_device_validate(&device)==NUS_BLOCK_OK);
    assert(nus_block_range_device_write(&device,(nus_block_request){1u,1u},
        write_buffer,sizeof write_buffer)==NUS_BLOCK_READ_ONLY);
    device.flush=NULL;
    assert(nus_block_range_device_flush(&device)==NUS_BLOCK_UNSUPPORTED);
    device.read=NULL;
    assert(nus_block_range_device_validate(&device)==NUS_BLOCK_INVALID);
}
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
static void test_11(void){
 nus_hid_key_event storage[2],out={0u,0u,0u};nus_hid_key_queue q;
 assert(nus_hid_key_event_valid((nus_hid_key_event){2,4,1}));
 assert(nus_hid_key_event_valid((nus_hid_key_event){0,0xE0,1}));
 assert(!nus_hid_key_event_valid((nus_hid_key_event){0,0,1}));
 assert(!nus_hid_key_event_valid((nus_hid_key_event){0,0xE8,1}));
 assert(nus_hid_key_queue_init(&q,storage,2u)==NUS_HID_KEY_OK);
 assert(nus_hid_key_queue_push(&q,(nus_hid_key_event){2,4,1})==NUS_HID_KEY_OK);
 assert(nus_hid_key_queue_push(&q,(nus_hid_key_event){0,0xE0,1})==NUS_HID_KEY_OK);
 assert(nus_hid_key_queue_push(&q,(nus_hid_key_event){0,5,1})==NUS_HID_KEY_FULL);
 assert(nus_hid_key_queue_pop(&q,&out)==NUS_HID_KEY_OK&&out.keycode==4u);
 assert(nus_hid_key_queue_push(&q,(nus_hid_key_event){0,5,1})==NUS_HID_KEY_OK);
 assert(nus_hid_key_queue_pop(&q,&out)==NUS_HID_KEY_OK&&out.keycode==0xE0u);
 assert(nus_hid_key_queue_pop(&q,&out)==NUS_HID_KEY_OK&&out.keycode==5u);
 assert(nus_hid_key_queue_pop(&q,&out)==NUS_HID_KEY_EMPTY);
}
static void test_12(void){const uint8_t f[14]={0,1,2,3,4,5,6,7,8,9,10,11,8,0};nus_eth_frame e;assert(nus_net_parse_ethernet(f,sizeof f,&e)==NUS_NET_OK&&e.ether_type==0x0800u);}
static void test_13(void){assert(nus_pcm_format_validate((nus_pcm_format){48000,2,16,4096}));assert(!nus_pcm_format_validate((nus_pcm_format){48000,2,12,4096}));}
static void test_14(void){const uint8_t d[]={4,3,0,0};nus_usb_descriptor x;assert(nus_usb_descriptor_read(d,sizeof d,&x)&&x.type==3);assert(!nus_usb_descriptor_read(d,1,&x));}
static void test_15(void){assert(nus_power_transition_valid(NUS_POWER_RUNNING,NUS_POWER_SUSPENDING));assert(!nus_power_transition_valid(NUS_POWER_HALTED,NUS_POWER_RUNNING));}
static void test_16(void){nus_ipc_frame_header h={1,2,16,9};assert(nus_ipc_frame_validate(&h,16,1024)==NUS_IPC_FRAME_OK);assert(nus_ipc_frame_validate(&h,8,1024)==NUS_IPC_FRAME_TRUNCATED);}
static void test_17(void){nus_capability c={1,2,7,3};assert(nus_capability_authorizes(&c,1,2,3,3));assert(nus_capability_authorizes(&c,1,2,7,3));assert(!nus_capability_authorizes(&c,1,2,8,3));assert(!nus_capability_authorizes(&c,9,2,1,3));assert(!nus_capability_authorizes(&c,1,9,1,3));assert(!nus_capability_authorizes(&c,1,2,1,4));assert(!nus_capability_authorizes(&c,1,2,0,3));c.generation=0u;assert(!nus_capability_authorizes(&c,1,2,1,0));c.generation=3u;c.rights=0u;assert(!nus_capability_authorizes(&c,1,2,1,3));}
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
 memset(m.sha256,0,sizeof m.sha256);assert(!nus_release_manifest_validate(&m));
 {
  static const uint8_t empty_digest[32]={
   0xe3u,0xb0u,0xc4u,0x42u,0x98u,0xfcu,0x1cu,0x14u,0x9au,0xfbu,0xf4u,0xc8u,0x99u,0x6fu,0xb9u,0x24u,
   0x27u,0xaeu,0x41u,0xe4u,0x64u,0x9bu,0x93u,0x4cu,0xa4u,0x95u,0x99u,0x1bu,0x78u,0x52u,0xb8u,0x55u
  };
  memcpy(m.sha256,empty_digest,sizeof empty_digest);
  assert(nus_release_manifest_verify_payload(&m,NULL,0u));
 }
 {
  static const uint8_t digest56[32]={
   0xdau,0x2au,0xe4u,0xd6u,0xb3u,0x67u,0x48u,0xf2u,0xa3u,0x18u,0xf2u,0x3eu,0x7au,0xb1u,0xdfu,0xdfu,
   0x45u,0xacu,0xdcu,0x9du,0x04u,0x9bu,0xd8u,0x0eu,0x59u,0xdeu,0x82u,0xa6u,0x08u,0x95u,0xf5u,0x62u
  };
  uint8_t payload[56];
  for(size_t i=0;i<sizeof payload;i++)payload[i]=(uint8_t)i;
  memcpy(m.sha256,digest56,sizeof digest56);
  assert(nus_release_manifest_verify_payload(&m,payload,sizeof payload));
 }
 {
  static const uint8_t digest100[32]={
   0xbcu,0xe0u,0xafu,0xf1u,0x9cu,0xf5u,0xaau,0x6au,0x74u,0x69u,0xa3u,0x0du,0x61u,0xd0u,0x4eu,0x43u,
   0x76u,0xe4u,0xbbu,0xf6u,0x38u,0x10u,0x52u,0xeeu,0x9eu,0x7fu,0x33u,0x92u,0x5cu,0x95u,0x4du,0x52u
  };
  uint8_t payload[100];
  for(size_t i=0;i<sizeof payload;i++)payload[i]=(uint8_t)i;
  memcpy(m.sha256,digest100,sizeof digest100);
  assert(nus_release_manifest_verify_payload(&m,payload,sizeof payload));
 }
}

/* Boundary and malformed-input regression coverage for all standalone contracts. */
static void test_boundaries(void) {
    const uint8_t short_tag[] = {1,0,0,0,7,0,0,0};
    const uint8_t valid_tag[] = {2,0,0,0,10,0,0,0,0xAA,0xBB};
    nus_boot_tag tag;
    assert(nus_boot_tag_at(NULL, 8u, 0u, &tag) == NUS_BOOT_INVALID);
    assert(nus_boot_tag_at(valid_tag, sizeof valid_tag, 0u, NULL) == NUS_BOOT_INVALID);
    assert(nus_boot_tag_at(short_tag, sizeof short_tag, 0u, &tag) == NUS_BOOT_MALFORMED);
    assert(nus_boot_tag_at(short_tag, sizeof short_tag, sizeof short_tag, &tag) == NUS_BOOT_TRUNCATED);
    assert(nus_boot_tag_at(valid_tag, sizeof valid_tag, 0u, &tag) == NUS_BOOT_OK);
    assert(tag.type == 2u && tag.size == 10u && tag.payload_size == 2u);
    assert(tag.payload[0] == 0xAAu && tag.payload[1] == 0xBBu);
    assert(nus_boot_tag_at(valid_tag, sizeof valid_tag, 1u, &tag) == NUS_BOOT_TRUNCATED);

    nus_kernel_handoff handoff = {0x1011u,0x1000u,0x1000u,0x3000u,0x1000u,64u};
    assert(nus_kernel_handoff_validate(&handoff) == NUS_KERNEL_INVALID);
    handoff.entry = 0x1010u; handoff.stack_start = 0x1800u;
    assert(nus_kernel_handoff_validate(&handoff) == NUS_KERNEL_INVALID);
    handoff.stack_start = UINT64_MAX - 7u; handoff.stack_size = 16u;
    assert(nus_kernel_handoff_validate(&handoff) == NUS_KERNEL_OVERFLOW);
    handoff.stack_start = 0x3000u; handoff.stack_size = 0x1000u; handoff.cpu_mode = 32u;
    assert(nus_kernel_handoff_validate(&handoff) == NUS_KERNEL_INVALID);
    handoff.cpu_mode = 64u; handoff.image_start = UINT64_MAX - 7u; handoff.image_size = 16u;
    assert(nus_kernel_handoff_validate(&handoff) == NUS_KERNEL_OVERFLOW);

    assert(!nus_memory_range_valid((nus_memory_range){0u,0u}));
    assert(!nus_memory_range_valid((nus_memory_range){UINT64_MAX-3u,8u}));
    assert(nus_memory_range_contains((nus_memory_range){0x1000u,0x1000u},
                                     (nus_memory_range){0x1fffu,1u}));
    assert(nus_memory_range_contains((nus_memory_range){0x1000u,0x1000u},
                                     (nus_memory_range){0x1000u,0x1000u}));
    assert(!nus_memory_range_contains((nus_memory_range){0x1000u,0x1000u},
                                      (nus_memory_range){0x2000u,1u}));
    assert(!nus_memory_ranges_overlap((nus_memory_range){0x1000u,0x1000u},
                                      (nus_memory_range){0x2000u,0x1000u}));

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

    assert(!nus_hid_key_event_valid((nus_hid_key_event){2u,4u,2u}));
    assert(!nus_hid_key_event_valid((nus_hid_key_event){1u,0x03u,0u}));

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
    app.abi_major = 1u;
    app.identifier = "1invalid"; app.identifier_length = 8u;
    assert(!nus_app_manifest_validate(&app));
    app.identifier = "valid..app"; app.identifier_length = 10u;
    assert(!nus_app_manifest_validate(&app));
    app.identifier = "valid."; app.identifier_length = 6u;
    assert(!nus_app_manifest_validate(&app));
    app.identifier = ".valid"; app.identifier_length = 6u;
    assert(!nus_app_manifest_validate(&app));
    app.identifier = "valid.app_2"; app.identifier_length = 11u;
    assert(nus_app_manifest_validate(&app));

    /* GPT usable partition bounds exclude the protective metadata sectors. */
    assert(nus_gpt_partition_range_valid((nus_gpt_partition_range){2u,2u},4u));
    assert(nus_gpt_partition_range_valid((nus_gpt_partition_range){2u,4094u},4096u));
    assert(!nus_gpt_partition_range_valid((nus_gpt_partition_range){1u,2u},4096u));
    assert(!nus_gpt_partition_range_valid((nus_gpt_partition_range){2u,4095u},4096u));
    assert(!nus_gpt_partition_range_valid((nus_gpt_partition_range){4u,3u},4096u));
    assert(!nus_gpt_partition_range_valid((nus_gpt_partition_range){2u,2u},3u));
    assert(!nus_gpt_partition_range_valid((nus_gpt_partition_range){2u,2u},0u));
    assert(nus_gpt_partition_ranges_overlap((nus_gpt_partition_range){10u,20u},
                                            (nus_gpt_partition_range){20u,30u}));
    assert(!nus_gpt_partition_ranges_overlap((nus_gpt_partition_range){10u,19u},
                                             (nus_gpt_partition_range){20u,30u}));
    assert(!nus_gpt_partition_ranges_overlap((nus_gpt_partition_range){30u,20u},
                                             (nus_gpt_partition_range){10u,40u}));

    nus_release_manifest release = {"1.0.0",5u,"x86_64",6u,{0}};
    assert(!nus_release_manifest_validate(&release));
    release.sha256[0] = 1u;
    release.version = "../1"; release.version_length = 4u;
    assert(!nus_release_manifest_validate(&release));
    release.version = "1.0.0"; release.version_length = 5u;
    release.architecture = "x86_64"; release.architecture_length = 6u;
    assert(nus_release_manifest_validate(&release));
    release.version = NULL;
    assert(!nus_release_manifest_validate(&release));
    release.version = "1.0.0"; release.version_length = 0u;
    assert(!nus_release_manifest_validate(&release));
    release.version_length = 5u;
    release.architecture = NULL;
    assert(!nus_release_manifest_validate(&release));
    release.architecture = "x86_64"; release.architecture_length = 65u;
    assert(!nus_release_manifest_validate(&release));
    release.architecture_length = 6u;
    release.architecture = "x86/64";
    assert(!nus_release_manifest_validate(&release));
    release.architecture = "x86_64";
    release.version = "1.0.0"; release.version_length = 65u;
    assert(!nus_release_manifest_validate(&release));

    /* Component 04: scheduler argument, capacity, and corrupt-state guards. */
    {
        nus_scheduler scheduler;
        uint32_t selected = 0xA5A5u;        nus_sched_init(&scheduler);        assert(nus_sched_add(NULL, (nus_sched_task){1u,1u,1u}) == NUS_SCHED_INVALID);        assert(nus_sched_next(&scheduler, NULL) == NUS_SCHED_INVALID);
        assert(nus_sched_next(&scheduler, &selected) == NUS_SCHED_EMPTY);
        assert(selected == 0xA5A5u);
        assert(nus_sched_add(&scheduler, (nus_sched_task){1u,32u,1u}) == NUS_SCHED_INVALID);
        for (uint32_t i = 1u; i <= NUS_SCHED_MAX_TASKS; ++i)
            assert(nus_sched_add(&scheduler, (nus_sched_task){i,1u,1u}) == NUS_SCHED_OK);
        assert(nus_sched_add(&scheduler, (nus_sched_task){100u,1u,1u}) == NUS_SCHED_FULL);
        scheduler.count = NUS_SCHED_MAX_TASKS + 1u;
        assert(nus_sched_next(&scheduler, &selected) == NUS_SCHED_INVALID);
        assert(nus_sched_set_runnable(&scheduler, 1u, 0) == NUS_SCHED_INVALID);
    }

    /* Component 05: descriptor layout and privilege encoding. */
    {
        nus_idt_gate64 gate;
        assert(nus_idt_gate_build(&gate, UINT64_C(0x123456789ABCDEF0), 8u, 3u, 3u));
        assert(gate.offset_low == 0xDEF0u && gate.offset_mid == 0x9ABCu);
        assert(gate.offset_high == 0x12345678u && gate.reserved == 0u);
        assert(gate.ist == 3u && gate.attributes == 0xEEu);
        assert(!nus_idt_gate_build(&gate, 0x1000u, 0u, 0u, 0u));
        assert(!nus_idt_gate_build(&gate, 0x1000u, 8u, 0u, 4u));
    }

    /* Component 06: resource type, flags, and adjacent ranges. */
    {
        nus_pci_resource a = {0x1000u,0x100u,0u,0u};
        nus_pci_resource adjacent = {0x1100u,0x100u,0u,0u};
        assert(nus_pci_resource_valid((nus_pci_resource){0x2000u,0x100u,1u,0u}));
        assert(!nus_pci_resource_valid((nus_pci_resource){0x2000u,0x100u,1u,1u}));
        assert(!nus_pci_resource_valid((nus_pci_resource){0x2000u,0x100u,2u,0u}));
        assert(!nus_pci_resource_valid((nus_pci_resource){0x2000u,0x100u,0u,2u}));
        assert(!nus_pci_resources_conflict(a, adjacent));
        assert(!nus_pci_resources_conflict(a, (nus_pci_resource){0x1000u,0x10u,1u,0u}));
    }

    /* Component 07: class matching and invalid match selector. */
    {
        nus_driver_id by_class = {0u,0u,0x03u,0x00u,1u};
        nus_pci_identity display = {0x1234u,0x5678u,0x03u,0x00u};
        assert(nus_driver_id_matches(by_class, display));
        display.subclass = 0x80u;
        assert(!nus_driver_id_matches(by_class, display));
        by_class.match_class = 2u;
        assert(!nus_driver_id_matches(by_class, display));
    }

    /* Component 08: exact capacity edge and arithmetic extremes. */
    {
        assert(nus_block_request_validate((nus_block_request){0u,1u},1u) == NUS_BLOCK_OK);
        assert(nus_block_request_validate((nus_block_request){UINT64_MAX,1u},UINT64_MAX) == NUS_BLOCK_OUT_OF_RANGE);
        assert(nus_block_request_validate((nus_block_request){0u,UINT32_MAX},UINT64_MAX) == NUS_BLOCK_OK);
        assert(nus_block_request_validate((nus_block_request){0u,1u},0u) == NUS_BLOCK_OUT_OF_RANGE);
    }

    /* Component 09: inode metadata contract and invalid-field rejection. */
    {
        nus_fs_metadata meta = {1u,4096u,100u,200u,1000u,1000u,0644u,1u,0u,NUS_FS_NODE_REGULAR};
        assert(nus_fs_metadata_validate(&meta));
        meta.type = NUS_FS_NODE_DIRECTORY;
        meta.permissions = 0755u;
        assert(nus_fs_metadata_validate(&meta));
        meta.type = NUS_FS_NODE_SYMLINK;
        assert(nus_fs_metadata_validate(&meta));
        assert(!nus_fs_metadata_validate(NULL));
        meta.inode_number = 0u;
        assert(!nus_fs_metadata_validate(&meta));
        meta.inode_number = 1u;
        meta.link_count = 0u;
        assert(!nus_fs_metadata_validate(&meta));
        meta.link_count = 1u;
        meta.permissions = 01000u;
        assert(!nus_fs_metadata_validate(&meta));
        meta.permissions = 0644u;
        meta.flags = 0x80000000u;
        assert(!nus_fs_metadata_validate(&meta));
        meta.flags = NUS_FS_META_IMMUTABLE | NUS_FS_META_APPEND_ONLY;
        assert(nus_fs_metadata_validate(&meta));
        meta.modified_ns = 99u;
        meta.created_ns = 100u;
        assert(!nus_fs_metadata_validate(&meta));
        meta.modified_ns = 200u;
        meta.created_ns = 100u;
        meta.type = (nus_fs_node_type)99;
        assert(!nus_fs_metadata_validate(&meta));
    }

    /* Component 09: bounded in-memory inode table lifecycle. */
    {
        nus_fs_inode_table table;
        nus_fs_inode_slot slots[2];
        nus_fs_metadata first = {41u,128u,10u,20u,100u,100u,0644u,1u,0u,NUS_FS_NODE_REGULAR};
        nus_fs_metadata second = {42u,0u,10u,10u,0u,0u,0755u,1u,0u,NUS_FS_NODE_DIRECTORY};
        const nus_fs_metadata *found;
        assert(nus_fs_inode_table_init(NULL,slots,2u) == NUS_FS_INODE_INVALID);
        assert(nus_fs_inode_table_init(&table,NULL,2u) == NUS_FS_INODE_INVALID);
        assert(nus_fs_inode_table_init(&table,slots,0u) == NUS_FS_INODE_INVALID);
        assert(nus_fs_inode_table_init(&table,slots,2u) == NUS_FS_INODE_OK);
        assert(table.count == 0u && table.capacity == 2u);
        assert(nus_fs_inode_table_insert(NULL,&first) == NUS_FS_INODE_INVALID);
        assert(nus_fs_inode_table_insert(&table,NULL) == NUS_FS_INODE_INVALID);
        assert(nus_fs_inode_table_insert(&table,&first) == NUS_FS_INODE_OK);
        assert(nus_fs_inode_table_insert(&table,&first) == NUS_FS_INODE_DUPLICATE);
        found = nus_fs_inode_table_find(&table,41u);
        assert(found != NULL && found->size_bytes == 128u);
        assert(nus_fs_inode_table_find(&table,0u) == NULL);
        assert(nus_fs_inode_table_find(&table,99u) == NULL);
        assert(nus_fs_inode_table_insert(&table,&second) == NUS_FS_INODE_OK);
        assert(table.count == 2u);
        {
            nus_fs_metadata third = {43u,1u,1u,1u,1u,1u,0600u,1u,0u,NUS_FS_NODE_REGULAR};
            assert(nus_fs_inode_table_insert(&table,&third) == NUS_FS_INODE_FULL);
        }
        second.permissions = 01000u;
        assert(nus_fs_inode_table_insert(&table,&second) == NUS_FS_INODE_INVALID);
        assert(nus_fs_inode_table_remove(&table,999u) == NUS_FS_INODE_NOT_FOUND);
        assert(nus_fs_inode_table_remove(&table,41u) == NUS_FS_INODE_OK);
        assert(table.count == 1u && nus_fs_inode_table_find(&table,41u) == NULL);
        assert(nus_fs_inode_table_insert(&table,&first) == NUS_FS_INODE_OK);
        assert(table.count == 2u);
        assert(nus_fs_inode_table_remove(&table,0u) == NUS_FS_INODE_INVALID);
        assert(nus_fs_inode_table_remove(&table,42u) == NUS_FS_INODE_OK);
        assert(nus_fs_inode_table_remove(&table,41u) == NUS_FS_INODE_OK);
        assert(table.count == 0u);
        assert(nus_fs_inode_table_init(&table,slots,2u) == NUS_FS_INODE_OK);
        assert(table.count == 0u && nus_fs_inode_table_find(&table,41u) == NULL);
    }

    /* Component 09: bounded directory-name index and entry lifecycle. */
    {
        nus_fs_directory_table table;
        nus_fs_directory_entry entries[2];
        const nus_fs_directory_entry *found;
        assert(nus_fs_directory_table_init(NULL,entries,2u) == NUS_FS_DIR_INVALID);
        assert(nus_fs_directory_table_init(&table,NULL,2u) == NUS_FS_DIR_INVALID);
        assert(nus_fs_directory_table_init(&table,entries,0u) == NUS_FS_DIR_INVALID);
        assert(nus_fs_directory_table_init(&table,entries,2u) == NUS_FS_DIR_OK);
        assert(table.count == 0u);
        assert(nus_fs_directory_insert(NULL,1u,2u,"readme",6u) == NUS_FS_DIR_INVALID);
        assert(nus_fs_directory_insert(&table,0u,2u,"readme",6u) == NUS_FS_DIR_INVALID);
        assert(nus_fs_directory_insert(&table,1u,0u,"readme",6u) == NUS_FS_DIR_INVALID);
        assert(nus_fs_directory_insert(&table,1u,2u,NULL,6u) == NUS_FS_DIR_INVALID);
        assert(nus_fs_directory_insert(&table,1u,2u,"",0u) == NUS_FS_DIR_INVALID);
        assert(nus_fs_directory_insert(&table,1u,2u,"../secret",9u) == NUS_FS_DIR_INVALID);
        assert(nus_fs_directory_insert(&table,1u,2u,".",1u) == NUS_FS_DIR_INVALID);
        assert(nus_fs_directory_insert(&table,1u,2u,"..",2u) == NUS_FS_DIR_INVALID);
        assert(nus_fs_directory_insert(&table,1u,2u,"bad/name",8u) == NUS_FS_DIR_INVALID);
        assert(nus_fs_directory_insert(&table,1u,2u,"sp ace",6u) == NUS_FS_DIR_INVALID);
        assert(nus_fs_directory_insert(&table,1u,2u,"nama-panjang-64-karakter-xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx",61u) == NUS_FS_DIR_OK);
        assert(nus_fs_directory_insert(&table,1u,3u,"readme.txt",10u) == NUS_FS_DIR_OK);
        assert(nus_fs_directory_insert(&table,1u,4u,"readme.txt",10u) == NUS_FS_DIR_DUPLICATE);
        assert(nus_fs_directory_insert(&table,9u,4u,"readme.txt",10u) == NUS_FS_DIR_FULL);
        found = nus_fs_directory_find(&table,1u,"readme.txt",10u);
        assert(found != NULL && found->child_inode == 3u);
        assert(nus_fs_directory_find(&table,9u,"readme.txt",10u) == NULL);
        assert(nus_fs_directory_find(&table,1u,"../secret",9u) == NULL);
        assert(nus_fs_directory_remove(&table,1u,"missing",7u) == NUS_FS_DIR_NOT_FOUND);
        assert(nus_fs_directory_remove(&table,1u,"readme.txt",10u) == NUS_FS_DIR_OK);
        assert(table.count == 1u);
        assert(nus_fs_directory_insert(&table,1u,5u,"next",4u) == NUS_FS_DIR_OK);
        assert(table.count == 2u);
        assert(nus_fs_directory_remove(&table,0u,"next",4u) == NUS_FS_DIR_INVALID);
        assert(nus_fs_directory_remove(&table,1u,"next",4u) == NUS_FS_DIR_OK);
        assert(nus_fs_directory_table_init(&table,entries,2u) == NUS_FS_DIR_OK);
        assert(table.count == 0u && nus_fs_directory_find(&table,1u,"readme.txt",10u) == NULL);
    }

    /* Component 09: parent path extraction without allocation. */
    {
        size_t offset = 77u, length = 88u;
        assert(nus_fs_path_parent("/a/b",4u,32u,&offset,&length) == 1);
        assert(offset == 0u && length == 2u);
        assert(nus_fs_path_parent("/a/",3u,32u,&offset,&length) == 1);
        assert(offset == 0u && length == 1u);
        assert(nus_fs_path_parent("/a/b/",5u,32u,&offset,&length) == 1);
        assert(offset == 0u && length == 2u);
        assert(nus_fs_path_parent("/a",2u,32u,&offset,&length) == 1);
        assert(offset == 0u && length == 1u);
        assert(nus_fs_path_parent("/",1u,32u,&offset,&length) == 0);
        assert(offset == 0u && length == 1u);
        assert(nus_fs_path_parent("/a/../b",7u,32u,&offset,&length) == -1);
        assert(nus_fs_path_parent("/a",2u,32u,NULL,&length) == -1);
    }

    /* Component 09: allocation-free path component iteration. */
    {
        size_t offset = 77u, length = 88u;
        assert(nus_fs_path_component_at("/one/two/",9u,9u,0u,&offset,&length) == 1);
        assert(offset == 1u && length == 3u);
        assert(nus_fs_path_component_at("/one/two/",9u,9u,1u,&offset,&length) == 1);
        assert(offset == 5u && length == 3u);
        assert(nus_fs_path_component_at("/one/two/",9u,9u,2u,&offset,&length) == 0);
        assert(nus_fs_path_component_at("/one/../two",11u,32u,0u,&offset,&length) == -1);
        assert(offset == 5u && length == 3u);
        assert(nus_fs_path_component_at("/one",4u,32u,0u,NULL,&length) == -1);
    }

    /* Component 09: path root, trailing separator, and exact length cap. */
    assert(nus_fs_path_validate("/",1u,1u) == NUS_PATH_OK);
    assert(nus_fs_path_validate("/folder/",8u,8u) == NUS_PATH_OK);
    assert(nus_fs_path_validate("/folder",7u,6u) == NUS_PATH_TOO_LONG);
    assert(nus_fs_path_validate("/a/./b",6u,255u) == NUS_PATH_OK);
    assert(nus_fs_path_validate("/a/..",5u,255u) == NUS_PATH_TRAVERSAL);
    assert(nus_fs_path_validate("/a/../",6u,255u) == NUS_PATH_TRAVERSAL);

    /* Component 10: accepted pixel sizes and exact mapped-size boundary. */
    assert(nus_framebuffer_validate((nus_framebuffer){0x1000u,2u,2u,4u,2u},8u));
    assert(nus_framebuffer_validate((nus_framebuffer){0x1000u,2u,2u,6u,3u},12u));
    assert(!nus_framebuffer_validate((nus_framebuffer){0x1000u,2u,2u,7u,4u},14u));
    assert(!nus_framebuffer_validate((nus_framebuffer){0x1000u,UINT32_MAX,1u,UINT32_MAX,4u},SIZE_MAX));
    assert(!nus_framebuffer_validate((nus_framebuffer){0u,2u,2u,8u,4u},16u));

    /* Component 11: pressed/released values and modifier byte preservation. */
    assert(nus_hid_key_event_valid((nus_hid_key_event){0xFFu,0x65u,0u}));
    assert(nus_hid_key_event_valid((nus_hid_key_event){0xFFu,0x65u,1u}));
    assert(nus_hid_key_event_valid((nus_hid_key_event){0u,0x66u,0u}));
    assert(!nus_hid_key_event_valid((nus_hid_key_event){0u,0x01u,2u}));

    /* Component 13: supported PCM limits and whole-frame buffer sizing. */    assert(nus_pcm_format_validate((nus_pcm_format){8000u,1u,8u,1u}));
    assert(nus_pcm_format_validate((nus_pcm_format){192000u,8u,32u,256u}));    assert(!nus_pcm_format_validate((nus_pcm_format){7999u,1u,8u,1u}));
    assert(!nus_pcm_format_validate((nus_pcm_format){192001u,1u,8u,1u}));    assert(!nus_pcm_format_validate((nus_pcm_format){48000u,9u,16u,18u}));
    assert(!nus_pcm_format_validate((nus_pcm_format){48000u,2u,24u,5u}));

    /* Component 14: USB descriptor header, length and output safety. */
    {
        const uint8_t descriptor_bytes[] = {3u,5u,0xA5u,0x5Au};
        nus_usb_descriptor descriptor;
        assert(nus_usb_descriptor_read(descriptor_bytes,sizeof descriptor_bytes,&descriptor));
        assert(descriptor.length == 3u && descriptor.type == 5u);
        assert(descriptor.bytes == descriptor_bytes);
        assert(!nus_usb_descriptor_read(NULL,sizeof descriptor_bytes,&descriptor));
        assert(!nus_usb_descriptor_read(descriptor_bytes,sizeof descriptor_bytes,NULL));
        assert(!nus_usb_descriptor_read(descriptor_bytes,0u,&descriptor));
        assert(!nus_usb_descriptor_read(descriptor_bytes,1u,&descriptor));
        {
            const uint8_t zero_length[] = {0u,5u};
            const uint8_t one_length[] = {1u,5u};
            const uint8_t too_long[] = {5u,5u,0u};
            assert(!nus_usb_descriptor_read(zero_length,sizeof zero_length,&descriptor));
            assert(!nus_usb_descriptor_read(one_length,sizeof one_length,&descriptor));
            assert(!nus_usb_descriptor_read(too_long,sizeof too_long,&descriptor));
        }
    }

    /* Component 15: legal state graph and invalid enum values. */
    assert(nus_power_transition_valid(NUS_POWER_RUNNING,NUS_POWER_SHUTTING_DOWN));
    assert(nus_power_transition_valid(NUS_POWER_SUSPENDING,NUS_POWER_RUNNING));
    assert(nus_power_transition_valid(NUS_POWER_SUSPENDED,NUS_POWER_RESUMING));
    assert(nus_power_transition_valid(NUS_POWER_RESUMING,NUS_POWER_SHUTTING_DOWN));
    assert(nus_power_transition_valid(NUS_POWER_SHUTTING_DOWN,NUS_POWER_HALTED));
    assert(!nus_power_transition_valid(NUS_POWER_RUNNING,NUS_POWER_SUSPENDED));
    assert(!nus_power_transition_valid(NUS_POWER_SUSPENDED,NUS_POWER_RUNNING));
    assert(!nus_power_transition_valid(NUS_POWER_HALTED,NUS_POWER_RUNNING));
    assert(!nus_power_transition_valid((nus_power_state)-1,NUS_POWER_RUNNING));
    assert(!nus_power_transition_valid(NUS_POWER_RUNNING,(nus_power_state)99));

    /* Component 16: IPC exact size, invalid identity, and zero payload. */
    {
        nus_ipc_frame_header ipc = {1u,7u,0u,1u};
        assert(nus_ipc_frame_validate(&ipc,0u,0u) == NUS_IPC_FRAME_OK);
        ipc.payload_length = 8u;
        assert(nus_ipc_frame_validate(&ipc,8u,8u) == NUS_IPC_FRAME_OK);
        assert(nus_ipc_frame_validate(&ipc,7u,8u) == NUS_IPC_FRAME_TRUNCATED);
        assert(nus_ipc_frame_validate(&ipc,8u,7u) == NUS_IPC_FRAME_TOO_LARGE);
        ipc.version = 2u;
        assert(nus_ipc_frame_validate(&ipc,8u,8u) == NUS_IPC_FRAME_INVALID);
        ipc.version = 1u; ipc.opcode = 0u;
        assert(nus_ipc_frame_validate(&ipc,8u,8u) == NUS_IPC_FRAME_INVALID);
        ipc.opcode = 7u; ipc.request_id = 0u;
        assert(nus_ipc_frame_validate(&ipc,8u,8u) == NUS_IPC_FRAME_INVALID);
    }

    /* Component 08: transfer byte count must fit the supplied buffer. */
    assert(nus_block_request_buffer_validate((nus_block_request){0u,2u},512u,1024u) == NUS_BLOCK_OK);
    assert(nus_block_request_buffer_validate((nus_block_request){0u,2u},512u,1023u) == NUS_BLOCK_BUFFER_TOO_SMALL);
    assert(nus_block_request_buffer_validate((nus_block_request){0u,0u},512u,1024u) == NUS_BLOCK_INVALID);
    assert(nus_block_request_buffer_validate((nus_block_request){0u,1u},0u,1024u) == NUS_BLOCK_INVALID);
    assert(nus_block_request_buffer_validate((nus_block_request){0u,UINT32_MAX},UINT32_MAX,1u) == NUS_BLOCK_BUFFER_TOO_SMALL);

    /* Component 14: complete USB descriptor-chain framing. */
    {
        const uint8_t chain[] = {2u,1u,3u,2u,0xAAu,2u,3u};
        const uint8_t truncated[] = {2u,1u,4u,2u,0xAAu};
        const uint8_t zero_length[] = {0u,1u};
        size_t count = 99u;
        assert(nus_usb_descriptor_chain_validate(chain,sizeof chain,&count));
        assert(count == 3u);
        count = 99u;
        assert(!nus_usb_descriptor_chain_validate(truncated,sizeof truncated,&count));
        assert(count == 99u);
        assert(!nus_usb_descriptor_chain_validate(zero_length,sizeof zero_length,&count));
        assert(!nus_usb_descriptor_chain_validate(NULL,sizeof chain,&count));
        assert(!nus_usb_descriptor_chain_validate(chain,sizeof chain,NULL));
        assert(!nus_usb_descriptor_chain_validate(chain,0u,&count));
    }

    /* Components 17-20: adversarial identity, length and range edges. */
    {
        nus_capability cap = {1u,2u,0xFFFFFFFFu,9u};
        assert(!nus_capability_authorizes(NULL,1u,2u,1u,9u));
        assert(!nus_capability_authorizes(&cap,0u,2u,1u,9u));
        assert(!nus_capability_authorizes(&cap,1u,0u,1u,9u));
        assert(nus_capability_authorizes(&cap,1u,2u,0xFFFFFFFFu,9u));
        assert(nus_capability_authorizes(&cap,1u,2u,0x80000000u,9u));
    }
    {
        char maximum_identifier[128];
        char embedded_nul[9] = {'v','a','l','i','d','.', 'a','p','p'};
        nus_app_manifest app;
        memset(maximum_identifier, 'a', sizeof maximum_identifier);
        app = (nus_app_manifest){maximum_identifier,sizeof maximum_identifier,1u,0u,0u};
        assert(nus_app_manifest_validate(&app));
        app.identifier = embedded_nul;
        app.identifier_length = sizeof embedded_nul;
        assert(nus_app_manifest_validate(&app));
        embedded_nul[6] = '\0';
        assert(!nus_app_manifest_validate(&app));
        app.identifier_length = 129u;
        assert(!nus_app_manifest_validate(&app));
    }
    {
        nus_gpt_partition_range first = {2u,2u};
        nus_gpt_partition_range last = {98u,98u};
        assert(nus_gpt_partition_range_valid(first,100u));
        assert(nus_gpt_partition_range_valid(last,100u));
        assert(!nus_gpt_partition_range_valid((nus_gpt_partition_range){99u,99u},100u));
        assert(!nus_gpt_partition_range_valid((nus_gpt_partition_range){2u,2u},2u));
        assert(nus_gpt_partition_ranges_overlap((nus_gpt_partition_range){2u,8u},
                                                (nus_gpt_partition_range){8u,12u}));
        assert(!nus_gpt_partition_ranges_overlap((nus_gpt_partition_range){2u,7u},
                                                 (nus_gpt_partition_range){8u,12u}));
    }
    {
        char token64[64];
        char bad_version[] = "1.0/0";
        nus_release_manifest release = {"1.0.0",5u,"x86_64",6u,{1u}};
        memset(token64,'v',sizeof token64);
        release.version = token64;
        release.version_length = sizeof token64;
        assert(nus_release_manifest_validate(&release));
        release.version = bad_version;
        release.version_length = sizeof bad_version - 1u;
        assert(!nus_release_manifest_validate(&release));
        release.version = "1.0.0";
        release.version_length = 5u;
        release.architecture = "x86_64";
        release.architecture_length = 6u;
        assert(nus_release_manifest_validate(&release));
    }

}


static void test_file_store(void) {
    nus_fs_file_store store;
    nus_fs_file_slot slots[2];
    uint8_t first[8], second[4];
    const char payload[] = "ABC";
    char output[8] = {0};
    size_t bytes = 99u;

    assert(nus_fs_file_store_init(NULL, slots, 2u) == NUS_FS_FILE_INVALID);
    assert(nus_fs_file_store_init(&store, NULL, 2u) == NUS_FS_FILE_INVALID);
    assert(nus_fs_file_store_init(&store, slots, 0u) == NUS_FS_FILE_INVALID);
    assert(nus_fs_file_store_init(&store, slots, 2u) == NUS_FS_FILE_OK);
    assert(nus_fs_file_register(&store, 0u, first, sizeof first) == NUS_FS_FILE_INVALID);
    assert(nus_fs_file_register(&store, 10u, NULL, sizeof first) == NUS_FS_FILE_INVALID);
    assert(nus_fs_file_register(&store, 10u, first, 0u) == NUS_FS_FILE_INVALID);
    assert(nus_fs_file_register(&store, 10u, first, sizeof first) == NUS_FS_FILE_OK);
    assert(nus_fs_file_register(&store, 10u, second, sizeof second) == NUS_FS_FILE_DUPLICATE);
    assert(nus_fs_file_register(&store, 11u, second, sizeof second) == NUS_FS_FILE_OK);
    assert(nus_fs_file_register(&store, 12u, second, sizeof second) == NUS_FS_FILE_FULL);
    assert(nus_fs_file_write(&store, 99u, 0u, payload, 3u) == NUS_FS_FILE_NOT_FOUND);
    assert(nus_fs_file_write(&store, 10u, 0u, NULL, 1u) == NUS_FS_FILE_INVALID);
    assert(nus_fs_file_write(&store, 10u, 7u, payload, 2u) == NUS_FS_FILE_NO_SPACE);
    assert(nus_fs_file_write(&store, 10u, 2u, payload, 3u) == NUS_FS_FILE_OK);
    assert(nus_fs_file_find(&store, 10u) != NULL);
    assert(nus_fs_file_find(&store, 10u)->size == 5u);
    assert(first[0] == 0u && first[1] == 0u);
    assert(nus_fs_file_read(&store, 10u, 0u, output, sizeof output, &bytes) == NUS_FS_FILE_OK);
    assert(bytes == 5u && output[0] == 0 && output[1] == 0);
    assert(memcmp(output + 2u, payload, 3u) == 0);
    assert(nus_fs_file_read(&store, 10u, 6u, output, 1u, &bytes) == NUS_FS_FILE_RANGE);
    assert(nus_fs_file_read(&store, 10u, 0u, NULL, 1u, &bytes) == NUS_FS_FILE_INVALID);
    assert(nus_fs_file_read(&store, 10u, 0u, output, 1u, NULL) == NUS_FS_FILE_INVALID);
    assert(nus_fs_file_truncate(&store, 10u, 8u) == NUS_FS_FILE_OK);
    assert(nus_fs_file_find(&store, 10u)->size == 8u && first[7] == 0u);
    assert(nus_fs_file_truncate(&store, 10u, 9u) == NUS_FS_FILE_NO_SPACE);
    assert(nus_fs_file_truncate(&store, 10u, 2u) == NUS_FS_FILE_OK);
    assert(first[2] == 0u && nus_fs_file_find(&store, 10u)->size == 2u);
    assert(nus_fs_file_unregister(&store, 99u) == NUS_FS_FILE_NOT_FOUND);
    assert(nus_fs_file_unregister(&store, 0u) == NUS_FS_FILE_INVALID);
    assert(nus_fs_file_unregister(&store, 10u) == NUS_FS_FILE_OK);
    assert(store.count == 1u && first[0] == 0u && first[7] == 0u);
    assert(nus_fs_file_find(&store, 10u) == NULL);
    assert(nus_fs_file_unregister(&store, 11u) == NUS_FS_FILE_OK);
    assert(store.count == 0u);
}

int main(void){
 test_01();test_02();test_03();test_04();test_05();test_06();test_07();test_08();test_block_range_device();test_09();test_10();
 test_11();test_12();test_13();test_14();test_15();test_16();test_17();test_18();test_19();test_20();
 test_boundaries();
 test_file_store();
 puts("[LULUS] 20 komponen: validasi kontrak native mandiri.");
 return 0;
}