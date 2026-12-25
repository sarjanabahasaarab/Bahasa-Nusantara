#ifndef NUSANTARA_OS_TCP_STATE_H
#define NUSANTARA_OS_TCP_STATE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nus_tcp_state {
 NUS_TCP_CLOSED=0,NUS_TCP_LISTEN,NUS_TCP_SYN_SENT,NUS_TCP_SYN_RECEIVED,
 NUS_TCP_ESTABLISHED,NUS_TCP_FIN_WAIT_1,NUS_TCP_FIN_WAIT_2,NUS_TCP_CLOSING,
 NUS_TCP_CLOSE_WAIT,NUS_TCP_LAST_ACK,NUS_TCP_TIME_WAIT
} nus_tcp_state;
typedef enum nus_tcp_state_status {
 NUS_TCP_STATE_OK=0,NUS_TCP_STATE_INVALID_ARGUMENT=-1,NUS_TCP_STATE_INVALID_TRANSITION=-2
} nus_tcp_state_status;
enum {
 NUS_TCP_STATE_FIN=0x001u,NUS_TCP_STATE_SYN=0x002u,NUS_TCP_STATE_RST=0x004u,
 NUS_TCP_STATE_PSH=0x008u,NUS_TCP_STATE_ACK=0x010u,NUS_TCP_STATE_URG=0x020u,
 NUS_TCP_STATE_ECE=0x040u,NUS_TCP_STATE_CWR=0x080u,NUS_TCP_STATE_NS=0x100u
};
typedef enum nus_tcp_local_event {
 NUS_TCP_LOCAL_PASSIVE_OPEN=1,NUS_TCP_LOCAL_ACTIVE_OPEN,NUS_TCP_LOCAL_CLOSE,NUS_TCP_LOCAL_TIMEOUT
} nus_tcp_local_event;
int nus_tcp_state_valid(nus_tcp_state state);
nus_tcp_state_status nus_tcp_state_local(nus_tcp_state current,nus_tcp_local_event event,nus_tcp_state *next);
/* Pure control-state transition; sequence windows, timers, packet output and congestion control are external. */
nus_tcp_state_status nus_tcp_state_receive(nus_tcp_state current,uint16_t flags,nus_tcp_state *next);
#ifdef __cplusplus
}
#endif
#endif
