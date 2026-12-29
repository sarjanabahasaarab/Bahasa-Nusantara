/* SPDX-License-Identifier: Apache-2.0 */
#include "boot.h"
#define BIT(n) (UINT32_C(1)<<(n))
static const char *const log_argv[]={"/sistem/layanan/logd"};
static const char *const device_argv[]={"/sistem/layanan/deviced"};
static const char *const storage_argv[]={"/sistem/layanan/vfsd"};
static const char *const account_argv[]={"/sistem/layanan/accountd"};
static const char *const graphics_argv[]={"/sistem/layanan/graphicald"};
static const char *const input_argv[]={"/sistem/layanan/inputd"};
static const char *const desktop_argv[]={"/sistem/layanan/desktopd"};
static const char *const shell_argv[]={"/sistem/bin/nushell"};
nus_init_status_t nus_init_boot(nus_init_manager_t *m,const nus_init_platform_t *p){
 uint32_t id; nus_init_status_t st;
 static const nus_init_service_spec_t services[]={
  {"pencatatan","/sistem/layanan/logd",log_argv,1u,0u,1u,NUS_INIT_RESTART_ALWAYS,8u,2u},
  {"perangkat","/sistem/layanan/deviced",device_argv,1u,BIT(0),1u,NUS_INIT_RESTART_ON_FAILURE,5u,3u},
  {"penyimpanan","/sistem/layanan/vfsd",storage_argv,1u,BIT(1),1u,NUS_INIT_RESTART_ON_FAILURE,5u,4u},
  {"akun","/sistem/layanan/accountd",account_argv,1u,BIT(0)|BIT(2),1u,NUS_INIT_RESTART_ON_FAILURE,5u,4u},
  {"grafis","/sistem/layanan/graphicald",graphics_argv,1u,BIT(1)|BIT(2),0u,NUS_INIT_RESTART_ON_FAILURE,3u,5u},
  {"masukan","/sistem/layanan/inputd",input_argv,1u,BIT(1),0u,NUS_INIT_RESTART_ON_FAILURE,3u,5u},
  {"desktop","/sistem/layanan/desktopd",desktop_argv,1u,BIT(3)|BIT(4)|BIT(5),0u,NUS_INIT_RESTART_ON_FAILURE,3u,8u},
  {"shell","/sistem/bin/nushell",shell_argv,1u,BIT(2)|BIT(3),0u,NUS_INIT_RESTART_ON_FAILURE,3u,8u}
 };
 size_t i;
 st=nus_init_manager_init(m,p);if(st!=NUS_INIT_OK)return st;
 for(i=0u;i<sizeof(services)/sizeof(services[0]);i++){
  st=nus_init_register(m,&services[i],&id);if(st!=NUS_INIT_OK)return st;
 }
 return nus_init_start_all(m);
}
