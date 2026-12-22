#ifndef NUSANTARA_COMPONENT_16_IPC_FRAME_H
#define NUSANTARA_COMPONENT_16_IPC_FRAME_H
#include <stddef.h>
#include <stdint.h>
typedef struct { uint16_t version; uint16_t opcode; uint32_t payload_length; uint64_t request_id; } nus_ipc_frame_header;
typedef enum { NUS_IPC_FRAME_OK=0,NUS_IPC_FRAME_INVALID=-1,NUS_IPC_FRAME_TRUNCATED=-2,NUS_IPC_FRAME_TOO_LARGE=-3 } nus_ipc_frame_status;
nus_ipc_frame_status nus_ipc_frame_validate(const nus_ipc_frame_header *header,size_t received,size_t maximum);
#endif
