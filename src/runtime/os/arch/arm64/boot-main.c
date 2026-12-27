/* SPDX-License-Identifier: Apache-2.0 */
#include <stddef.h>
#include <stdint.h>
#include "fdt-pmm-bootstrap.h"
#include "arm64-pmm-guard.h"
#include "fdt-memory.h"
#include "fdt-simple-framebuffer.h"
#include "framebuffer-pmm.h"
#include "framebuffer-boot-handoff.h"
#include "boot-identity-sources.h"
#include "boot-identity-linker-layout.h"
#include "boot-identity-apply.h"
#include "boot-identity-framebuffer.h"
#include "boot-identity-framebuffer.h"
#include "mmu-activation-preflight.h"
#include "page-table-pool-pmm.h"
#include "boot-transition-handoff.h"
#include "exception.h"
#include "mmu-control.h"
#include "kernel-va-layout.h"
#include "framebuffer-boot-plan.h"
#include "framebuffer-boot-activate.h"
#include "desktop-session-v1.h"
#include "desktop-shell-v1.h"
#include "desktop-runtime-v1.h"
#include "desktop-runtime-renderer-v1.h"
#include "desktop-window-manager-v1.h"
#define FDT_MAX_BYTES (2u * 1024u * 1024u)
#define MAX_RAM 32u
#define MAX_RESERVED 128u
#define BITMAP_BYTES (64u * 1024u)
#define UART0 UINT64_C(0x09000000)
#define PAGE_SIZE UINT64_C(4096)
#define BOOT_PAGE_TABLE_POOL_PAGES UINT64_C(128)
extern uint8_t _image_start[], _image_end[];
extern uint8_t _text_start[], _text_end[];
extern uint8_t _rodata_start[], _rodata_end[];
extern uint8_t _data_start[], _data_end[];
extern uint8_t _stack_start[], _stack_end[];
extern uint8_t _bss_start[], _bss_end[];
extern uint8_t arm64_stack_bottom[], arm64_stack_top[];
extern uint8_t arm64_exception_vectors[];
static nusantara_os_physical_frame_allocator_t allocator;
static nusantara_arm64_pmm_guard_t pmm_guard;
static nusantara_arm64_page_table_pool_t boot_page_table_pool;
static nusantara_arm64_mmu_t boot_mmu;
static nusantara_arm64_boot_transition_handoff_t boot_transition_handoff;
static nusantara_arm64_kernel_va_layout_t boot_kernel_va_layout;
static nusantara_arm64_framebuffer_window_t boot_framebuffer_window;
static nusantara_arm64_framebuffer_window_entry_t boot_framebuffer_window_entries[4];
static nusantara_arm64_framebuffer_window_mapping_t boot_framebuffer_mapping;
static nusantara_arm64_framebuffer_boot_plan_t boot_framebuffer_plan;
static nusantara_arm64_desktop_session_v1_t boot_desktop_session;
static nusantara_arm64_desktop_runtime_v1_t boot_desktop_runtime;
static nusantara_arm64_desktop_runtime_renderer_v1_t boot_desktop_renderer;
static uint8_t state_map[BITMAP_BYTES];
static nusantara_os_memory_extent_t ram_in[MAX_RAM], reserved_in[MAX_RESERVED];
static nusantara_os_memory_extent_t ram_out[MAX_RAM], reserved_out[MAX_RESERVED];
static nusantara_os_memory_extent_t framebuffer_ram[MAX_RAM];
static nusantara_os_memory_extent_t framebuffer_reserved[MAX_RESERVED];
static void puts_uart(const char *s) {
 volatile uint32_t *flags=(volatile uint32_t *)(uintptr_t)(UART0+0x18u);
 volatile uint32_t *data=(volatile uint32_t *)(uintptr_t)UART0;
 while(*s) { while((*flags&(1u<<5))!=0u){} *data=(uint32_t)(uint8_t)*s++; }
}
static void puts_hex64(uint64_t value) {
 static const char digits[]="0123456789ABCDEF";
 char out[16];unsigned i;
 for(i=0u;i<16u;++i)out[15u-i]=digits[(value>>(i*4u))&UINT64_C(15)];
 for(i=0u;i<16u;++i){char c[2]={out[i],0};puts_uart(c);}
}

/* Before MMU activation, QEMU virt and the current ARM64 boot contract expose
 * managed RAM through its identity physical address. This callback supplies
 * that writable boot-time alias only for a PMM-allocated, page-aligned range. */
static void *resolve_boot_identity_page_table_storage(
 void *context,uint64_t physical_base,size_t byte_length)
{
 (void)context;
 if(byte_length==0u||physical_base>UINTPTR_MAX||
    byte_length>UINTPTR_MAX-(uintptr_t)physical_base||
    (physical_base&UINT64_C(4095))!=0u)
  return 0;
 return (void *)(uintptr_t)physical_base;
}


/* Reserve a framebuffer VA window above the complete 40-bit physical
 * address space. The identity map can therefore never collide with this
 * alias: boot identity sources are rejected at or above 1 TiB. The stack,
 * heap and page-table windows are reservations for the next VM milestones;
 * the currently executing boot stack and PMM page-table pool keep their
 * validated identity aliases until those subsystems migrate deliberately. */
static int activate_framebuffer_boot_display(void)
{
 const nusantara_arm64_framebuffer_boot_handoff_t *handoff =
     nusantara_arm64_framebuffer_handoff_get();
 nusantara_arm64_kernel_va_region_t regions[NUSANTARA_ARM64_KERNEL_VA_REGION_COUNT];
 const uint64_t high_base = UINT64_C(0x0000010000000000);
 const uint64_t stack_length = UINT64_C(0x01000000);
 const uint64_t heap_length = UINT64_C(0x04000000);
 const uint64_t page_tables_length = UINT64_C(0x00100000);
 uint64_t heap_base, page_tables_base, framebuffer_base;
 nusantara_arm64_framebuffer_boot_plan_status_t plan_status;
 nusantara_arm64_framebuffer_boot_activate_status_t activate_status;
 nusantara_arm64_framebuffer_splash_status_t splash_status;
 if (handoff == 0 ||
     handoff->state != NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_VALID) {
  puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_ABSENT\r\n");
  return 0;
 }
 if ((uint64_t)(uintptr_t)_image_end <= (uint64_t)(uintptr_t)_image_start ||
     handoff->physical_span.length == 0u ||
     (handoff->physical_span.length & (PAGE_SIZE - 1u)) != 0u) {
  puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_VA_LAYOUT_INVALID\r\n");
  return 1;
 }
 heap_base = high_base + stack_length;
 page_tables_base = heap_base + heap_length;
 framebuffer_base = page_tables_base + page_tables_length;
 regions[0].kind = NUSANTARA_ARM64_KERNEL_VA_IMAGE;
 regions[0].base = (uint64_t)(uintptr_t)_image_start;
 regions[0].length = (uint64_t)(uintptr_t)_image_end - regions[0].base;
 regions[1].kind = NUSANTARA_ARM64_KERNEL_VA_STACK;
 regions[1].base = high_base;
 regions[1].length = stack_length;
 regions[2].kind = NUSANTARA_ARM64_KERNEL_VA_HEAP;
 regions[2].base = heap_base;
 regions[2].length = heap_length;
 regions[3].kind = NUSANTARA_ARM64_KERNEL_VA_PAGE_TABLES;
 regions[3].base = page_tables_base;
 regions[3].length = page_tables_length;
 regions[4].kind = NUSANTARA_ARM64_KERNEL_VA_FRAMEBUFFER_WINDOW;
 regions[4].base = framebuffer_base;
 regions[4].length = handoff->physical_span.length;
 if (nusantara_arm64_kernel_va_layout_init(&boot_kernel_va_layout,
      regions, NUSANTARA_ARM64_KERNEL_VA_REGION_COUNT) !=
      NUSANTARA_ARM64_KERNEL_VA_OK) {
  puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_VA_LAYOUT_INVALID\r\n");
  return 1;
 }
 puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_VA_LAYOUT_VALID\r\n");
 plan_status = nusantara_arm64_framebuffer_boot_plan_prepare(
     handoff, &boot_kernel_va_layout, &boot_framebuffer_window,
     boot_framebuffer_window_entries, 4u, &boot_framebuffer_plan);
 if (plan_status != NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_READY) {
  puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_FAIL\r\n");
  return 1;
 }
 puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_READY\r\n");
 activate_status = nusantara_arm64_framebuffer_boot_splash_activate(
     &boot_framebuffer_plan, &boot_framebuffer_window, &boot_mmu,
     &boot_framebuffer_mapping, &splash_status);
 if (activate_status != NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_OK ||
     splash_status != NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_OK) {
  puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_BOOT_SPLASH_FAIL\r\n");
  return 1;
 }
 puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_BOOT_SPLASH_ACTIVE\r\n");
 return 0;
}


static int activate_native_desktop_session(void)
{
 const nusantara_arm64_framebuffer_boot_handoff_t *handoff =
     nusantara_arm64_framebuffer_handoff_get();
 nusantara_arm64_desktop_bridge_result_t result;
 if (handoff == 0 ||
     handoff->state != NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_VALID) {
  puts_uart("NUSANTARA_ARM64_DESKTOP_SESSION_FRAMEBUFFER_ABSENT\r\n");
  return 0;
 }
 if (nusantara_arm64_desktop_session_open_v1(
       &boot_desktop_session, &handoff->framebuffer,
       &boot_framebuffer_mapping) != NUSANTARA_ARM64_DESKTOP_SESSION_OK) {
  puts_uart("NUSANTARA_ARM64_DESKTOP_SESSION_FAIL: OPEN\r\n");
  return 1;
 }
 if (nusantara_arm64_desktop_shell_render_v1(
       &boot_desktop_session, &handoff->framebuffer,
       &boot_framebuffer_mapping, &result) !=
       NUSANTARA_ARM64_DESKTOP_SESSION_OK ||
     result.commands_processed < 6u || result.pixels_written == 0u) {
  (void)nusantara_arm64_desktop_session_close_v1(&boot_desktop_session);
  puts_uart("NUSANTARA_ARM64_DESKTOP_SESSION_FAIL: SHELL_RENDER\r\n");
  return 1;
 }
 /* The shell paints the top bar at (0,0). Verify the actual mapped
  * framebuffer bytes, not only the compositor's command counters. */
 {
  const volatile uint8_t *pixel;
#if defined(__aarch64__)
  __asm__ volatile("dsb osh" ::: "memory");
#endif
  if (!boot_desktop_session.surface.active ||
      boot_desktop_session.surface.pixels == 0 ||
      boot_desktop_session.surface.width == 0u ||
      boot_desktop_session.surface.height == 0u ||
      boot_desktop_session.surface.stride < 4u) {
   (void)nusantara_arm64_desktop_session_close_v1(&boot_desktop_session);
   puts_uart("NUSANTARA_ARM64_DESKTOP_FIRST_FRAME_CONTENT_FAIL: SURFACE\r\n");
   return 1;
  }
  pixel = (const volatile uint8_t *)boot_desktop_session.surface.pixels;
  if (handoff->framebuffer.format == NUSANTARA_ARM64_FDT_FB_A8R8G8B8 ||
      handoff->framebuffer.format == NUSANTARA_ARM64_FDT_FB_X8R8G8B8) {
   if (pixel[0] != 49u || pixel[1] != 31u ||
       pixel[2] != 19u || pixel[3] != 255u) {
    (void)nusantara_arm64_desktop_session_close_v1(&boot_desktop_session);
    puts_uart("NUSANTARA_ARM64_DESKTOP_FIRST_FRAME_CONTENT_FAIL: PIXEL\r\n");
    return 1;
   }
  } else if (handoff->framebuffer.format == NUSANTARA_ARM64_FDT_FB_A8B8G8R8 ||
             handoff->framebuffer.format == NUSANTARA_ARM64_FDT_FB_X8B8G8R8) {
   if (pixel[0] != 19u || pixel[1] != 31u ||
       pixel[2] != 49u || pixel[3] != 255u) {
    (void)nusantara_arm64_desktop_session_close_v1(&boot_desktop_session);
    puts_uart("NUSANTARA_ARM64_DESKTOP_FIRST_FRAME_CONTENT_FAIL: PIXEL\r\n");
    return 1;
   }
  } else {
   (void)nusantara_arm64_desktop_session_close_v1(&boot_desktop_session);
   puts_uart("NUSANTARA_ARM64_DESKTOP_FIRST_FRAME_CONTENT_FAIL: FORMAT\r\n");
   return 1;
  }
 }
 /* Start the first managed window through the same runtime callback
  * used for subsequent redraw requests. Tiny firmware framebuffers retain
  * the verified shell-only first frame rather than creating clipped windows. */
 if (handoff->framebuffer.width >= 240u &&
     handoff->framebuffer.height >= 180u) {
  nusantara_arm64_window_config_v1_t config;
  uint32_t window_id = 0u;
  const uint32_t window_width = handoff->framebuffer.width > 420u
      ? 420u : handoff->framebuffer.width - 40u;
  const uint32_t window_height = handoff->framebuffer.height > 320u
      ? 260u : handoff->framebuffer.height - 80u;
  if (nusantara_arm64_desktop_runtime_init_v1(&boot_desktop_runtime,
       handoff->framebuffer.width, handoff->framebuffer.height, 0u) !=
       NUSANTARA_ARM64_DESKTOP_RUNTIME_OK) {
   (void)nusantara_arm64_desktop_session_close_v1(&boot_desktop_session);
   puts_uart("NUSANTARA_ARM64_DESKTOP_RUNTIME_INIT_FAIL\r\n");
   return 1;
  }
  config.x = 24;
  config.y = 48;
  config.width = window_width;
  config.height = window_height;
  config.min_width = 120u;
  config.min_height = 80u;
  config.max_width = 0u;
  config.max_height = 0u;
  config.workspace = 0u;
  config.flags = NUSANTARA_ARM64_WINDOW_RESIZABLE;
  if (nusantara_arm64_window_create_v1(&boot_desktop_runtime.windows,
       &config, &window_id) != NUSANTARA_ARM64_WINDOW_OK ||
      nusantara_arm64_desktop_runtime_set_window_title_v1(
       &boot_desktop_runtime, window_id, "BERKAS") !=
       NUSANTARA_ARM64_DESKTOP_RUNTIME_OK) {
   (void)nusantara_arm64_desktop_session_close_v1(&boot_desktop_session);
   puts_uart("NUSANTARA_ARM64_DESKTOP_FIRST_WINDOW_FAIL\r\n");
   return 1;
  }
  nusantara_arm64_desktop_runtime_renderer_init_v1(&boot_desktop_renderer,
      &boot_desktop_session, &handoff->framebuffer, &boot_framebuffer_mapping);
  if (nusantara_arm64_desktop_runtime_render_pending_v1(
       &boot_desktop_runtime,
       nusantara_arm64_desktop_runtime_renderer_callback_v1,
       &boot_desktop_renderer) != NUSANTARA_ARM64_DESKTOP_RUNTIME_OK ||
      boot_desktop_renderer.last_result.commands_processed == 0u ||
      boot_desktop_renderer.last_result.pixels_written == 0u) {
   (void)nusantara_arm64_desktop_session_close_v1(&boot_desktop_session);
   puts_uart("NUSANTARA_ARM64_DESKTOP_FIRST_WINDOW_RENDER_FAIL\r\n");
   return 1;
  }
  puts_uart("NUSANTARA_ARM64_DESKTOP_RUNTIME_RENDERER_ACTIVE\r\n");
  puts_uart("NUSANTARA_ARM64_DESKTOP_FIRST_WINDOW_PRESENTED\r\n");
 } else {
  puts_uart("NUSANTARA_ARM64_DESKTOP_WINDOW_SKIPPED_SMALL_FRAMEBUFFER\r\n");
 }
 puts_uart("NUSANTARA_ARM64_DESKTOP_SESSION_ACTIVE\r\n");
 puts_uart("NUSANTARA_ARM64_DESKTOP_FIRST_FRAME_CONTENT_VALIDATED\r\n");
 puts_uart("NUSANTARA_ARM64_DESKTOP_FIRST_FRAME_PRESENTED\r\n");
 return 0;
}

static uint32_t be32(const uint8_t *p) {
 return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];
}
static int make_extent(uint64_t start,uint64_t end,nusantara_os_memory_extent_t *out) {
 uint64_t lo=start&~UINT64_C(4095), hi;
 if(!out||end<=start||end>UINT64_MAX-4095u)return 0;
 hi=(end+4095u)&~UINT64_C(4095);
 if(hi<=lo)return 0;
 out->base=lo;out->length=hi-lo;return 1;
}
int nusantara_arm64_boot_main(uint64_t dtb_phys) {
 const uint8_t *dtb=(const uint8_t *)(uintptr_t)dtb_phys;
 uint32_t dtb_size;
 size_t ram_count=0u, reserved_count=0u, extra_count=2u;
 nusantara_os_memory_extent_t extra[3];
 nusantara_arm64_fdt_memory_result_t decoded={0u,0u};
 nusantara_arm64_fdt_framebuffer_t framebuffer;
 nusantara_os_memory_extent_t framebuffer_reservation;
 nusantara_arm64_framebuffer_memory_kind_t framebuffer_kind;
 nusantara_arm64_fdt_fb_result_t framebuffer_result;
 nusantara_arm64_boot_identity_sources_t identity_sources;
 nusantara_arm64_boot_identity_sources_result_t identity_result;
 nusantara_arm64_boot_identity_linker_layout_t linker_layout;
 nusantara_arm64_boot_identity_plan_t linker_plan;
 uint64_t probe;
 puts_uart("NUSANTARA_ARM64_BOOT_MAIN_ENTERED\r\n");
 if(!dtb_phys||(dtb_phys&7u)){puts_uart("NUSANTARA_ARM64_PMM_FAIL: DTB address\r\n");return 1;}
 dtb_size=be32(dtb+4u);
 if(dtb_size<40u||dtb_size>FDT_MAX_BYTES){puts_uart("NUSANTARA_ARM64_PMM_FAIL: DTB size\r\n");return 2;}
 puts_uart("NUSANTARA_ARM64_DTB_HEADER_VALID\r\n");
 puts_uart("NUSANTARA_ARM64_IDENTITY_MANIFEST_BEGIN\r\n");
 linker_layout.text_base=(uint64_t)(uintptr_t)_text_start;
 linker_layout.text_length=(uint64_t)(uintptr_t)_text_end-linker_layout.text_base;
 linker_layout.rodata_base=(uint64_t)(uintptr_t)_rodata_start;
 linker_layout.rodata_length=(uint64_t)(uintptr_t)_rodata_end-linker_layout.rodata_base;
 linker_layout.data_base=(uint64_t)(uintptr_t)_data_start;
 linker_layout.data_length=(uint64_t)(uintptr_t)_data_end-linker_layout.data_base;
 linker_layout.stack_base=(uint64_t)(uintptr_t)_stack_start;
 linker_layout.stack_length=(uint64_t)(uintptr_t)_stack_end-linker_layout.stack_base;
 linker_layout.bss_base=(uint64_t)(uintptr_t)_bss_start;
 linker_layout.bss_length=(uint64_t)(uintptr_t)_bss_end-linker_layout.bss_base;
 if(nusantara_arm64_boot_identity_linker_plan_build(&linker_layout,&linker_plan)!=
    NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_OK){
  puts_uart("NUSANTARA_ARM64_LINKER_WX_MANIFEST_FAIL\r\n");return 9;
 }
 puts_uart("NUSANTARA_ARM64_LINKER_WX_MANIFEST_VALID\r\n");
 identity_sources.image_base=(uint64_t)(uintptr_t)_image_start;
 identity_sources.image_length=(uint64_t)(uintptr_t)_image_end-identity_sources.image_base;
 identity_sources.stack_base=(uint64_t)(uintptr_t)arm64_stack_bottom;
 identity_sources.stack_length=(uint64_t)(uintptr_t)arm64_stack_top-identity_sources.stack_base;
 identity_sources.dtb_base=dtb_phys;
 identity_sources.dtb_length=(uint64_t)dtb_size;
 if(nusantara_arm64_boot_identity_sources_build_linker(&identity_sources,&linker_layout,&identity_result)!=
    NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OK){
  puts_uart("NUSANTARA_ARM64_IDENTITY_MANIFEST_FAIL\r\n");return 9;
 }
 puts_uart("NUSANTARA_ARM64_IDENTITY_SOURCES_VALID\r\n");
 puts_uart("NUSANTARA_ARM64_IDENTITY_WX_SOURCES_VALID\r\n");
 puts_uart("NUSANTARA_ARM64_REQUIRED_MAPPINGS_PENDING\r\n");
 if(dtb_phys>UINT64_MAX-(uint64_t)dtb_size||
    !make_extent((uint64_t)(uintptr_t)_image_start,(uint64_t)(uintptr_t)_image_end,&extra[0])||
    !make_extent(dtb_phys,dtb_phys+(uint64_t)dtb_size,&extra[1])){
  puts_uart("NUSANTARA_ARM64_PMM_FAIL: reservation range\r\n");return 3;
 }
 /* Decode RAM separately so framebuffer memory is classified before PMM
  * bootstrap. The PMM bootstrap performs its own authoritative extraction. */
 puts_uart("NUSANTARA_ARM64_FDT_MEMORY_DECODE_BEGIN\r\n");
 if(!nusantara_arm64_fdt_extract_memory(dtb,dtb_size,framebuffer_ram,MAX_RAM,
      framebuffer_reserved,MAX_RESERVED,&decoded)){
  puts_uart("NUSANTARA_ARM64_PMM_FAIL: FDT memory decode\r\n");return 4;
 }
 puts_uart("NUSANTARA_ARM64_FDT_MEMORY_DECODE_OK\r\n");
 framebuffer_result=nusantara_arm64_fdt_probe_simple_framebuffer(dtb,dtb_size,PAGE_SIZE,
      &framebuffer,&framebuffer_reservation);
 puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_PROBE_DONE\r\n");
 if(framebuffer_result==NUSANTARA_ARM64_FDT_FB_INVALID){
  puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_FAIL: invalid FDT descriptor\r\n");return 5;
 }
 if(framebuffer_result==NUSANTARA_ARM64_FDT_FB_VALID){
  if(nusantara_arm64_framebuffer_pmm_prepare(&framebuffer,PAGE_SIZE,
       framebuffer_ram,decoded.memory_count,extra,3u,&extra_count,
       &framebuffer_kind)!=NUSANTARA_ARM64_FRAMEBUFFER_PMM_OK){
   puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_FAIL: unsafe RAM classification\r\n");return 5;
  }
  if(nusantara_arm64_framebuffer_handoff_publish(
       &framebuffer,&framebuffer_reservation,framebuffer_kind)!=
       NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_OK){
   puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_FAIL: boot handoff\r\n");return 5;
  }
  if(framebuffer_kind==NUSANTARA_ARM64_FRAMEBUFFER_RAM_BACKED)
   puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_RAM_RESERVED\r\n");
  else
   puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY\r\n");
 } else {
  /* Only a genuinely absent compatible node is optional. */
  nusantara_arm64_framebuffer_handoff_clear();
  puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_NOT_PRESENT\r\n");
 }
 puts_uart("NUSANTARA_ARM64_PMM_BOOTSTRAP_BEGIN\r\n");
 if(nusantara_arm64_fdt_pmm_bootstrap(dtb,dtb_size,&allocator,
   state_map,sizeof(state_map),ram_in,MAX_RAM,reserved_in,MAX_RESERVED,
   ram_out,MAX_RAM,&ram_count,reserved_out,MAX_RESERVED,&reserved_count,
   extra,extra_count)!=NUSANTARA_ARM64_FDT_PMM_OK){
  puts_uart("NUSANTARA_ARM64_PMM_FAIL: FDT/PMM bootstrap\r\n");return 6;
 }
 puts_uart("NUSANTARA_ARM64_PMM_BOOTSTRAP_OK\r\n");
 if(nusantara_arm64_pmm_guard_init(&pmm_guard,&allocator)!=0){
  puts_uart("NUSANTARA_ARM64_PMM_GUARD_INSTALL_FAILED\\r\\n");return 20;
 }
 puts_uart("NUSANTARA_ARM64_PMM_GUARD_INSTALLED\\r\\n");
 if(ram_count==0u||reserved_count<2u||nusantara_os_pmm_total_frames(&allocator)==0u||nusantara_os_pmm_free_frames(&allocator)==0u){
  puts_uart("NUSANTARA_ARM64_PMM_FAIL: empty PMM map\r\n");return 7;
 }
 puts_uart("NUSANTARA_ARM64_PMM_COUNTS_VALID\r\n");
 if(nusantara_os_pmm_allocate(&allocator,&probe)!=NUSANTARA_OS_PMM_OK||
    nusantara_os_pmm_free(&allocator,probe)!=NUSANTARA_OS_PMM_OK){
  puts_uart("NUSANTARA_ARM64_PMM_FAIL: allocator smoke test\r\n");return 8;
 }

 puts_uart("NUSANTARA_ARM64_PAGE_TABLE_POOL_BEGIN\r\n");
 {
  uint64_t pool_base=0u;
  nusantara_arm64_page_table_pool_pmm_status_t pool_status=
   nusantara_arm64_page_table_pool_pmm_init(&boot_page_table_pool,&boot_mmu,
    &allocator,BOOT_PAGE_TABLE_POOL_PAGES,
    resolve_boot_identity_page_table_storage,0,&pool_base);
  if(pool_status!=NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_OK){
   puts_uart("NUSANTARA_ARM64_PAGE_TABLE_POOL_FAIL\r\n");return 10;
  }
  puts_uart("NUSANTARA_ARM64_PAGE_TABLE_POOL_ALLOCATED\r\n");
  if(nusantara_arm64_boot_identity_sources_build_linker_complete(
      &identity_sources,&linker_layout,pool_base,BOOT_PAGE_TABLE_POOL_PAGES,
      &identity_result)!=NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OK){
   puts_uart("NUSANTARA_ARM64_COMPLETE_IDENTITY_MANIFEST_FAIL\r\n");return 11;
  }
  puts_uart("NUSANTARA_ARM64_COMPLETE_IDENTITY_MANIFEST_VALID\r\n");
  {
   const nusantara_arm64_framebuffer_boot_handoff_t *fb_handoff=
       nusantara_arm64_framebuffer_handoff_get();
   if(fb_handoff!=0&&fb_handoff->state==NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_VALID){
    {
     const nusantara_arm64_boot_identity_framebuffer_status_t fb_status=
       nusantara_arm64_boot_identity_plan_append_framebuffer(
        &identity_result.identity_plan,&fb_handoff->framebuffer,
        fb_handoff->memory_kind);
     if(fb_status!=NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_OK){
      size_t ri;
      puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_IDENTITY_MAP_FAIL status=0x");
      puts_hex64((uint64_t)fb_status);
      puts_uart(" base=0x");puts_hex64(fb_handoff->framebuffer.physical_base);
      puts_uart(" bytes=0x");puts_hex64(fb_handoff->framebuffer.byte_length);
      puts_uart(" ranges=0x");puts_hex64((uint64_t)identity_result.identity_plan.count);
      puts_uart("\r\n");
      for(ri=0u;ri<identity_result.identity_plan.count;++ri){
       const nusantara_arm64_boot_identity_range_t *range=
         &identity_result.identity_plan.ranges[ri];
       puts_uart("IDENTITY_RANGE role=0x");puts_hex64((uint64_t)range->role);
       puts_uart(" base=0x");puts_hex64(range->physical_base);
       puts_uart(" bytes=0x");puts_hex64(range->length);
       puts_uart(" attr=0x");puts_hex64((uint64_t)range->attribute_index);
       puts_uart("\r\n");
      }
      return 16;
     }
    }
    identity_result.covered_roles_mask|=
      NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER);
    puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_IDENTITY_MAP_VALID\r\n");
   } else {
    puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_IDENTITY_MAP_ABSENT\r\n");
   }
  }
  if(nusantara_arm64_boot_identity_plan_apply(&boot_mmu,
      &identity_result.identity_plan)!=NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_OK){
   puts_uart("NUSANTARA_ARM64_IDENTITY_PTE_APPLY_FAIL\r\n");return 12;
  }
  puts_uart("NUSANTARA_ARM64_IDENTITY_PTES_APPLIED\r\n");
  if(nusantara_arm64_mmu_activation_preflight(&boot_mmu,
      &identity_result.identity_plan,boot_mmu.root.physical_address,
      identity_result.identity_plan.present_mask)!=
      NUSANTARA_ARM64_MMU_ACTIVATION_READY){
   puts_uart("NUSANTARA_ARM64_IDENTITY_MAPPING_PREFLIGHT_FAIL\r\n");return 13;
  }
  puts_uart("NUSANTARA_ARM64_IDENTITY_MAPPING_PREFLIGHT_OK\r\n");
  {
   uint64_t vector_base=(uint64_t)(uintptr_t)arm64_exception_vectors;
   uint64_t vector_length=NUSANTARA_ARM64_EXCEPTION_VECTOR_BYTES;
   uint64_t exception_stack_base=(uint64_t)(uintptr_t)arm64_stack_bottom;
   uint64_t exception_stack_length=(uint64_t)(uintptr_t)arm64_stack_top-
       exception_stack_base;
   uint64_t transition_entry=(uint64_t)(uintptr_t)&nusantara_arm64_mmu_enable_el1;
   uint64_t transition_base=transition_entry&~UINT64_C(4095);
   uint64_t transition_length=PAGE_SIZE;
   if(nusantara_arm64_boot_transition_handoff_prepare(&boot_mmu,
       &identity_result.identity_plan,boot_mmu.root.physical_address,
       identity_result.identity_plan.present_mask,vector_base,vector_length,
       exception_stack_base,exception_stack_length,transition_base,
       transition_length,&boot_transition_handoff)!=
       NUSANTARA_ARM64_BOOT_HANDOFF_READY||
      !nusantara_arm64_boot_transition_handoff_valid(&boot_transition_handoff)){
    puts_uart("NUSANTARA_ARM64_EXCEPTION_TRANSITION_HANDOFF_FAIL\r\n");return 14;
   }
   puts_uart("NUSANTARA_ARM64_EXCEPTION_TRANSITION_HANDOFF_READY\r\n");
   if(!nusantara_arm64_install_exception_vectors()){
    puts_uart("NUSANTARA_ARM64_EXCEPTION_VBAR_INSTALL_FAIL\r\n");return 15;
   }
   puts_uart("NUSANTARA_ARM64_EXCEPTION_VECTORS_INSTALLED\r\n");
  }
  /* All live boot RAM, UART, optional framebuffer, page tables, exception
   * vectors, and the active stack now have verified identity mappings. */
  if(!nusantara_arm64_mmu_enable_el1(boot_mmu.root.physical_address)||
     !nusantara_arm64_mmu_is_enabled()){
   puts_uart("NUSANTARA_ARM64_MMU_ENABLE_FAIL\r\n");return 17;
  }
  puts_uart("NUSANTARA_ARM64_MMU_ENABLED\r\n");
 }
 puts_uart("NUSANTARA_ARM64_PMM_READY\r\n");
 /* Activate the display only after EL1 translation is enabled. The 1 TiB
  * VA boundary is outside the 40-bit physical identity-map address space. */
 {
  const nusantara_arm64_framebuffer_boot_handoff_t *handoff =
      nusantara_arm64_framebuffer_handoff_get();
  if (handoff != 0 &&
      handoff->state == NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_VALID) {
   puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_READY\r\n");
   if (activate_framebuffer_boot_display() != 0) {
    puts_uart("NUSANTARA_ARM64_DISPLAY_ACTIVATION_FAILED\r\n");
    return 18;
   }
   if (activate_native_desktop_session() != 0) {
    puts_uart("NUSANTARA_ARM64_DESKTOP_SESSION_ACTIVATION_FAILED\r\n");
    return 19;
   }
  } else {
   puts_uart("NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_ABSENT\r\n");
  }
 }
 return 0;
}
