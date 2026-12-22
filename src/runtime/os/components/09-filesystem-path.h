#ifndef NUSANTARA_COMPONENT_09_FILESYSTEM_PATH_H
#define NUSANTARA_COMPONENT_09_FILESYSTEM_PATH_H
#include <stddef.h>
typedef enum { NUS_PATH_OK=0,NUS_PATH_INVALID=-1,NUS_PATH_TOO_LONG=-2,NUS_PATH_TRAVERSAL=-3 } nus_path_status;
nus_path_status nus_fs_path_validate(const char *path,size_t length,size_t maximum);
/* 1=found, 0=end, -1=invalid; outputs change only when found. */
int nus_fs_path_component_at(const char *path,size_t length,size_t maximum,size_t index,size_t *component_offset,size_t *component_length);
/* Return 1=parent found, 0=root has no parent, -1=invalid; outputs change only on success. */
int nus_fs_path_parent(const char *path,size_t length,size_t maximum,size_t *parent_offset,size_t *parent_length);
#endif
