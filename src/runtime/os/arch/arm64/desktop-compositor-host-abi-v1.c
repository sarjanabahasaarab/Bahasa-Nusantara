/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-compositor-host-abi-v1.h"
#include "desktop-compositor-wire-abi-v1.h"
#include "framebuffer-native-surface.h"
#include <limits.h>
uint32_t nusantara_arm64_desktop_host_abi_version_v1(void) { return NUSANTARA_ARM64_DESKTOP_HOST_ABI_VERSION; }
nusantara_arm64_desktop_host_status_t nusantara_arm64_desktop_host_execute_v1(
 uint8_t *pixels,uint64_t pixel_buffer_length,uint32_t width,uint32_t height,uint32_t stride_bytes,
 uint32_t pixel_format,const uint8_t *wire_bytes,size_t wire_length,size_t command_count,
 size_t *commands_processed,size_t *pixels_written)
{
 nusantara_arm64_native_framebuffer_surface_t surface;
 nusantara_arm64_desktop_bridge_result_t result;
 uint64_t row_bytes,required_bytes;
 nusantara_arm64_desktop_bridge_status_t status;
 if(commands_processed==0 || pixels_written==0) return NUSANTARA_ARM64_DESKTOP_HOST_INVALID_ARGUMENT;
 *commands_processed=0u; *pixels_written=0u;
 if(pixels==0 || width==0u || height==0u || stride_bytes==0u || (command_count!=0u && wire_bytes==0))
  return NUSANTARA_ARM64_DESKTOP_HOST_INVALID_ARGUMENT;
 if(pixel_format<(uint32_t)NUSANTARA_ARM64_FDT_FB_A8R8G8B8 || pixel_format>(uint32_t)NUSANTARA_ARM64_FDT_FB_X8B8G8R8)
  return NUSANTARA_ARM64_DESKTOP_HOST_INVALID_FORMAT;
 if((uint64_t)width>UINT64_MAX/4u) return NUSANTARA_ARM64_DESKTOP_HOST_INVALID_SURFACE;
 row_bytes=(uint64_t)width*4u;
 if((uint64_t)stride_bytes<row_bytes) return NUSANTARA_ARM64_DESKTOP_HOST_INVALID_SURFACE;
 if((uint64_t)(height-1u)>(UINT64_MAX-row_bytes)/stride_bytes) return NUSANTARA_ARM64_DESKTOP_HOST_INVALID_SURFACE;
 required_bytes=(uint64_t)(height-1u)*stride_bytes+row_bytes;
 if(required_bytes>pixel_buffer_length) return NUSANTARA_ARM64_DESKTOP_HOST_BUFFER_TOO_SMALL;
 if(command_count>NUSANTARA_ARM64_DESKTOP_HOST_MAX_COMMANDS ||
    command_count>SIZE_MAX/NUSANTARA_ARM64_DESKTOP_WIRE_RECORD_SIZE ||
    wire_length!=command_count*NUSANTARA_ARM64_DESKTOP_WIRE_RECORD_SIZE)
  return NUSANTARA_ARM64_DESKTOP_HOST_WIRE_ERROR;
 surface.pixels=pixels; surface.byte_length=pixel_buffer_length; surface.width=width;
 surface.height=height; surface.stride=stride_bytes;
 surface.format=(nusantara_arm64_fdt_fb_format_t)pixel_format; surface.active=1;
 status=nusantara_arm64_desktop_compositor_execute_wire_v1(&surface,wire_bytes,wire_length,command_count,&result);
 *commands_processed=result.commands_processed; *pixels_written=result.pixels_written;
 if(status==NUSANTARA_ARM64_DESKTOP_BRIDGE_OK) return NUSANTARA_ARM64_DESKTOP_HOST_OK;
 if(status==NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_ARGUMENT || status==NUSANTARA_ARM64_DESKTOP_BRIDGE_TOO_MANY_COMMANDS)
  return NUSANTARA_ARM64_DESKTOP_HOST_WIRE_ERROR;
 return NUSANTARA_ARM64_DESKTOP_HOST_SURFACE_ERROR;
}
