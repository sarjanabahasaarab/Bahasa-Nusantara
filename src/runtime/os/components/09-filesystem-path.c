#include "09-filesystem-path.h"
nus_path_status nus_fs_path_validate(const char *p,size_t n,size_t max){
 if(!p||n==0u||max==0u)return NUS_PATH_INVALID;
 if(n>max)return NUS_PATH_TOO_LONG;
 if(p[0]!='/')return NUS_PATH_INVALID;
 for(size_t i=0;i<n;i++){
  unsigned char c=(unsigned char)p[i];
  if(c==0u||c<0x20u||c==0x7Fu)return NUS_PATH_INVALID;
  if(c=='/'&&i+1u<n&&p[i+1u]=='/' )return NUS_PATH_INVALID;
  if(c=='.'&&i+1u<n&&p[i+1u]=='.'&&(i==0u||p[i-1u]=='/')&&(i+2u==n||p[i+2u]=='/'))return NUS_PATH_TRAVERSAL;
 }
 return NUS_PATH_OK;
}
