/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "desktop-compositor-host-abi-v1.h"
int main(void)
{
 uint8_t pixels[40]; const uint8_t wire[24]={1,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0x11,0x22,0x33,0xff};
 size_t processed=99u,written=99u; memset(pixels,0,sizeof(pixels));
 assert(nusantara_arm64_desktop_host_abi_version_v1()==1u);
 assert(nusantara_arm64_desktop_host_execute_v1(pixels,sizeof(pixels),2u,2u,12u,2u,wire,sizeof(wire),1u,&processed,&written)==NUSANTARA_ARM64_DESKTOP_HOST_OK);
 assert(processed==1u && written==1u && pixels[16]==0x33u && pixels[17]==0x22u && pixels[18]==0x11u);
 processed=written=99u;
 assert(nusantara_arm64_desktop_host_execute_v1(pixels,sizeof(pixels),2u,2u,7u,2u,wire,sizeof(wire),1u,&processed,&written)==NUSANTARA_ARM64_DESKTOP_HOST_INVALID_SURFACE);
 assert(processed==0u && written==0u);
 assert(nusantara_arm64_desktop_host_execute_v1(pixels,20u,2u,2u,12u,2u,wire,sizeof(wire),1u,&processed,&written)==NUSANTARA_ARM64_DESKTOP_HOST_BUFFER_TOO_SMALL);
 assert(nusantara_arm64_desktop_host_execute_v1(pixels,sizeof(pixels),2u,2u,12u,99u,wire,sizeof(wire),1u,&processed,&written)==NUSANTARA_ARM64_DESKTOP_HOST_INVALID_FORMAT);
 assert(nusantara_arm64_desktop_host_execute_v1(pixels,sizeof(pixels),2u,2u,12u,2u,wire,23u,1u,&processed,&written)==NUSANTARA_ARM64_DESKTOP_HOST_WIRE_ERROR);
 assert(nusantara_arm64_desktop_host_execute_v1(pixels,sizeof(pixels),2u,2u,12u,2u,wire,sizeof(wire),1u,0,&written)==NUSANTARA_ARM64_DESKTOP_HOST_INVALID_ARGUMENT);
 return 0;
}
