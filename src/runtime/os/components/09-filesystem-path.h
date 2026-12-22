#ifndef NUSANTARA_COMPONENT_09_FILESYSTEM_PATH_H
#define NUSANTARA_COMPONENT_09_FILESYSTEM_PATH_H
#include <stddef.h>
typedef enum { NUS_PATH_OK=0,NUS_PATH_INVALID=-1,NUS_PATH_TOO_LONG=-2,NUS_PATH_TRAVERSAL=-3 } nus_path_status;
nus_path_status nus_fs_path_validate(const char *path,size_t length,size_t maximum);
#endif
