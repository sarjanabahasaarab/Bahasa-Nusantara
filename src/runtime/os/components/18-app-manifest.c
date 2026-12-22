#include "18-app-manifest.h"
int nus_app_manifest_validate(const nus_app_manifest *m){
 if(!m||!m->identifier||m->identifier_length==0u||m->identifier_length>128u||m->abi_major==0u)return 0;
 for(size_t i=0;i<m->identifier_length;i++){
  unsigned char c=(unsigned char)m->identifier[i];
  if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='-'||c=='_'))return 0;
 }
 return 1;
}
