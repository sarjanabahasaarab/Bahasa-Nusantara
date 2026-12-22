#include "20-release-manifest.h"
static int safe_token(const char *s,size_t n){
 if(!s||n==0u||n>64u)return 0;
 for(size_t i=0;i<n;i++){
  unsigned char c=(unsigned char)s[i];
  if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='-'||c=='_'))return 0;
 }
 return 1;
}
int nus_release_manifest_validate(const nus_release_manifest *m){
 uint8_t any=0u;
 if(!m||!safe_token(m->version,m->version_length)||!safe_token(m->architecture,m->architecture_length))return 0;
 for(size_t i=0;i<32u;i++)any|=m->sha256[i];
 return any!=0u;
}
