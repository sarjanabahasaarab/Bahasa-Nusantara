/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-interaction-v1.h"
#include <string.h>
static void recount(nusantara_arm64_fm_interaction_t *ui) {
 size_t i,n=0u;
 for(i=0u;i<ui->controller->item_count;i++)if(ui->selected[i])++n;
 ui->selection_count=n;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_interaction_init_v1(nusantara_arm64_fm_interaction_t *ui,nusantara_arm64_fm_controller_t *c) {
 if(!ui||!c||!c->store)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 memset(ui,0,sizeof(*ui));ui->controller=c;return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_interaction_select_v1(nusantara_arm64_fm_interaction_t *ui,size_t index,int additive) {
 if(!ui||!ui->controller||index>=ui->controller->item_count)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 if(!additive)memset(ui->selected,0,sizeof(ui->selected));
 ui->selected[index]=(unsigned char)!ui->selected[index];recount(ui);ui->context_menu_open=0;
 return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_interaction_clear_selection_v1(nusantara_arm64_fm_interaction_t *ui) {
 if(!ui||!ui->controller)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 memset(ui->selected,0,sizeof(ui->selected));ui->selection_count=0u;ui->context_menu_open=0;
 return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_interaction_open_context_v1(nusantara_arm64_fm_interaction_t *ui,size_t index) {
 if(!ui||!ui->controller||index>=ui->controller->item_count)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 if(!ui->selected[index]){memset(ui->selected,0,sizeof(ui->selected));ui->selected[index]=1u;recount(ui);}
 ui->context_index=index;ui->context_menu_flags=NUSANTARA_ARM64_FM_MENU_DELETE;
 if(ui->selection_count==1u)ui->context_menu_flags|=NUSANTARA_ARM64_FM_MENU_COPY|NUSANTARA_ARM64_FM_MENU_MOVE|NUSANTARA_ARM64_FM_MENU_RENAME;
 ui->context_menu_open=1;return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_interaction_close_context_v1(nusantara_arm64_fm_interaction_t *ui) {
 if(!ui)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 ui->context_menu_open=0;ui->context_menu_flags=0u;return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_interaction_request_delete_v1(nusantara_arm64_fm_interaction_t *ui) {
 if(!ui||!ui->controller||ui->selection_count==0u||!ui->context_menu_open||(ui->context_menu_flags&NUSANTARA_ARM64_FM_MENU_DELETE)==0u)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 ui->delete_confirmation_open=1;ui->context_menu_open=0;return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_interaction_cancel_delete_v1(nusantara_arm64_fm_interaction_t *ui) {
 if(!ui||!ui->delete_confirmation_open)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 ui->delete_confirmation_open=0;return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_interaction_confirm_delete_v1(nusantara_arm64_fm_interaction_t *ui) {
 char paths[NUSANTARA_ARM64_FM_SELECTION_MAX][NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX];
 size_t i,n=0u;nusantara_arm64_fm_status_t st=NUSANTARA_ARM64_FM_OK;
 if(!ui||!ui->controller||!ui->delete_confirmation_open)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 for(i=0u;i<ui->controller->item_count;i++)if(ui->selected[i]){if(n>=NUSANTARA_ARM64_FM_SELECTION_MAX)return NUSANTARA_ARM64_FM_NO_SPACE;strcpy(paths[n++],ui->controller->items[i].path);}
 if(n==0u)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 ui->delete_confirmation_open=0;
 for(i=0u;i<n;i++){st=nusantara_arm64_fm_delete_file_v1(ui->controller->store,paths[i]);if(st!=NUSANTARA_ARM64_FM_OK)break;}
 if(st==NUSANTARA_ARM64_FM_OK)st=nusantara_arm64_fm_controller_refresh_v1(ui->controller);
 if(st==NUSANTARA_ARM64_FM_OK){memset(ui->selected,0,sizeof(ui->selected));ui->selection_count=0u;ui->context_menu_flags=0u;ui->context_menu_open=0;}
 return st;
}
