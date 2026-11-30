/* SPDX-License-Identifier: Apache-2.0 */
#include "string.h"
void *memset(void *d,int v,size_t n){unsigned char *p=d;size_t i;for(i=0;i<n;i++)p[i]=(unsigned char)v;return d;}
void *memcpy(void *d,const void *s,size_t n){unsigned char *p=d;const unsigned char *q=s;size_t i;for(i=0;i<n;i++)p[i]=q[i];return d;}
void *memchr(const void *s,int v,size_t n){const unsigned char *p=s;size_t i;for(i=0;i<n;i++)if(p[i]==(unsigned char)v)return (void *)(p+i);return NULL;}
int strcmp(const char *a,const char *b){while(*a&&*a==*b){++a;++b;}return (int)(unsigned char)*a-(int)(unsigned char)*b;}
