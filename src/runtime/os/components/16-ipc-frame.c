#include "16-ipc-frame.h"
nus_ipc_frame_status nus_ipc_frame_validate(const nus_ipc_frame_header *h,size_t received,size_t max){
 if(!h||h->version!=1u||h->opcode==0u||h->request_id==0u)return NUS_IPC_FRAME_INVALID;
 if((size_t)h->payload_length>max)return NUS_IPC_FRAME_TOO_LARGE;
 if(received<(size_t)h->payload_length)return NUS_IPC_FRAME_TRUNCATED;
 return NUS_IPC_FRAME_OK;
}
