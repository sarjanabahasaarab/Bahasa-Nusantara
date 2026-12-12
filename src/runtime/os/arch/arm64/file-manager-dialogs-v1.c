/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-dialogs-v1.h"
#include <string.h>
static int directory_exists(const nusantara_arm64_fm_store_t *store,const char *path) {
 size_t i;
 if(!store||!path)return 0;
 for(i=0u;i<store->count;i++)
  if(strcmp(store->entries[i].path,path)==0)
   return store->entries[i].kind==NUSANTARA_ARM64_FM_DIRECTORY;
 return 0;
}
static int valid_leaf_name(const char *name) {
 size_t i,n;
 if(!name)return 0;
 n=strlen(name);
 if(n==0u||n>=NUSANTARA_ARM64_FM_DIALOG_TEXT_MAX||
    (n==1u&&name[0]=='.')||(n==2u&&name[0]=='.'&&name[1]=='.'))return 0;
 for(i=0u;i<n;i++)
  if(name[i]=='/'||name[i]=='\\'||name[i]==':'||(unsigned char)name[i]<32u)return 0;
 return 1;
}
nusantara_arm64_fm_dialog_status_t nusantara_arm64_fm_dialogs_init_v1(
 nusantara_arm64_fm_dialogs_t *d,nusantara_arm64_fm_controller_t *c) {
 if(!d||!c||!c->store)return NUSANTARA_ARM64_FM_DIALOG_INVALID_ARGUMENT;
 memset(d,0,sizeof(*d));d->controller=c;
 return NUSANTARA_ARM64_FM_DIALOG_OK;
}
nusantara_arm64_fm_dialog_status_t nusantara_arm64_fm_dialog_begin_v1(
 nusantara_arm64_fm_dialogs_t *d,nusantara_arm64_fm_action_t action) {
 if(!d||!d->controller||!d->controller->has_selection||
    d->controller->selected_index>=d->controller->item_count)
  return NUSANTARA_ARM64_FM_DIALOG_INVALID_ARGUMENT;
 if(action!=NUSANTARA_ARM64_FM_ACTION_COPY&&
    action!=NUSANTARA_ARM64_FM_ACTION_MOVE&&
    action!=NUSANTARA_ARM64_FM_ACTION_RENAME)
  return NUSANTARA_ARM64_FM_DIALOG_INVALID_ARGUMENT;
 d->action=action;d->source_index=d->controller->selected_index;
 d->destination_directory[0]='\\0';d->new_name[0]='\\0';
 d->last_operation_status=NUSANTARA_ARM64_FM_OK;d->open=1;
 return NUSANTARA_ARM64_FM_DIALOG_OK;
}
nusantara_arm64_fm_dialog_status_t nusantara_arm64_fm_dialog_set_destination_v1(
 nusantara_arm64_fm_dialogs_t *d,const char *directory) {
 size_t n;
 if(!d||!directory)return NUSANTARA_ARM64_FM_DIALOG_INVALID_ARGUMENT;
 if(!d->open)return NUSANTARA_ARM64_FM_DIALOG_NOT_OPEN;
 if(d->action!=NUSANTARA_ARM64_FM_ACTION_COPY&&d->action!=NUSANTARA_ARM64_FM_ACTION_MOVE)
  return NUSANTARA_ARM64_FM_DIALOG_INVALID_ARGUMENT;
 n=strlen(directory);
 if(n==0u||n>=sizeof(d->destination_directory)||
    !directory_exists(d->controller->store,directory))
  return NUSANTARA_ARM64_FM_DIALOG_INVALID_DESTINATION;
 memcpy(d->destination_directory,directory,n+1u);
 return NUSANTARA_ARM64_FM_DIALOG_OK;
}
nusantara_arm64_fm_dialog_status_t nusantara_arm64_fm_dialog_set_name_v1(
 nusantara_arm64_fm_dialogs_t *d,const char *name) {
 size_t n;
 if(!d||!name)return NUSANTARA_ARM64_FM_DIALOG_INVALID_ARGUMENT;
 if(!d->open)return NUSANTARA_ARM64_FM_DIALOG_NOT_OPEN;
 if(d->action!=NUSANTARA_ARM64_FM_ACTION_RENAME)
  return NUSANTARA_ARM64_FM_DIALOG_INVALID_ARGUMENT;
 if(!valid_leaf_name(name))return NUSANTARA_ARM64_FM_DIALOG_INVALID_NAME;
 n=strlen(name);memcpy(d->new_name,name,n+1u);
 return NUSANTARA_ARM64_FM_DIALOG_OK;
}
nusantara_arm64_fm_dialog_status_t nusantara_arm64_fm_dialog_confirm_v1(
 nusantara_arm64_fm_dialogs_t *d) {
 nusantara_arm64_fm_status_t st;
 if(!d||!d->controller)return NUSANTARA_ARM64_FM_DIALOG_INVALID_ARGUMENT;
 if(!d->open)return NUSANTARA_ARM64_FM_DIALOG_NOT_OPEN;
 if(d->source_index>=d->controller->item_count)
  return NUSANTARA_ARM64_FM_DIALOG_INVALID_ARGUMENT;
 if(d->action==NUSANTARA_ARM64_FM_ACTION_RENAME) {
  if(!valid_leaf_name(d->new_name))return NUSANTARA_ARM64_FM_DIALOG_INVALID_NAME;
 } else if(!directory_exists(d->controller->store,d->destination_directory))
  return NUSANTARA_ARM64_FM_DIALOG_INVALID_DESTINATION;
 if(nusantara_arm64_fm_controller_select_v1(d->controller,d->source_index)!=NUSANTARA_ARM64_FM_OK)
  return NUSANTARA_ARM64_FM_DIALOG_INVALID_ARGUMENT;
 st=nusantara_arm64_fm_controller_dispatch_v1(d->controller,d->action,
  d->action==NUSANTARA_ARM64_FM_ACTION_RENAME?0:d->destination_directory,
  d->action==NUSANTARA_ARM64_FM_ACTION_RENAME?d->new_name:0);
 d->last_operation_status=st;
 if(st!=NUSANTARA_ARM64_FM_OK)return NUSANTARA_ARM64_FM_DIALOG_OPERATION_FAILED;
 d->open=0;return NUSANTARA_ARM64_FM_DIALOG_OK;
}
nusantara_arm64_fm_dialog_status_t nusantara_arm64_fm_dialog_cancel_v1(
 nusantara_arm64_fm_dialogs_t *d) {
 if(!d)return NUSANTARA_ARM64_FM_DIALOG_INVALID_ARGUMENT;
 if(!d->open)return NUSANTARA_ARM64_FM_DIALOG_NOT_OPEN;
 d->open=0;d->destination_directory[0]='\\0';d->new_name[0]='\\0';
 return NUSANTARA_ARM64_FM_DIALOG_OK;
}
