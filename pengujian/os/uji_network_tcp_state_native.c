#include <assert.h>
#include <stdio.h>
#include "../../src/runtime/os/network/tcp-state.h"

static void local(nus_tcp_state from, nus_tcp_local_event event, nus_tcp_state expected)
{
    nus_tcp_state next = NUS_TCP_CLOSED;
    assert(nus_tcp_state_local(from, event, &next) == NUS_TCP_STATE_OK);
    assert(next == expected);
}

static void receive(nus_tcp_state from, uint16_t flags, nus_tcp_state expected)
{
    nus_tcp_state next = NUS_TCP_CLOSED;
    assert(nus_tcp_state_receive(from, flags, &next) == NUS_TCP_STATE_OK);
    assert(next == expected);
}

int main(void)
{
    nus_tcp_state next = NUS_TCP_ESTABLISHED;

    assert(nus_tcp_state_valid(NUS_TCP_CLOSED));
    assert(nus_tcp_state_valid(NUS_TCP_TIME_WAIT));
    assert(!nus_tcp_state_valid((nus_tcp_state)99));

    local(NUS_TCP_CLOSED, NUS_TCP_LOCAL_PASSIVE_OPEN, NUS_TCP_LISTEN);
    local(NUS_TCP_CLOSED, NUS_TCP_LOCAL_ACTIVE_OPEN, NUS_TCP_SYN_SENT);
    local(NUS_TCP_LISTEN, NUS_TCP_LOCAL_CLOSE, NUS_TCP_CLOSED);
    local(NUS_TCP_SYN_SENT, NUS_TCP_LOCAL_CLOSE, NUS_TCP_CLOSED);
    local(NUS_TCP_ESTABLISHED, NUS_TCP_LOCAL_CLOSE, NUS_TCP_FIN_WAIT_1);
    local(NUS_TCP_CLOSE_WAIT, NUS_TCP_LOCAL_CLOSE, NUS_TCP_LAST_ACK);
    local(NUS_TCP_FIN_WAIT_2, NUS_TCP_LOCAL_TIMEOUT, NUS_TCP_CLOSED);

    receive(NUS_TCP_LISTEN, NUS_TCP_STATE_SYN, NUS_TCP_SYN_RECEIVED);
    receive(NUS_TCP_SYN_RECEIVED, NUS_TCP_STATE_ACK, NUS_TCP_ESTABLISHED);
    receive(NUS_TCP_SYN_SENT, NUS_TCP_STATE_SYN | NUS_TCP_STATE_ACK, NUS_TCP_ESTABLISHED);
    receive(NUS_TCP_SYN_SENT, NUS_TCP_STATE_SYN, NUS_TCP_SYN_RECEIVED);
    receive(NUS_TCP_ESTABLISHED, NUS_TCP_STATE_ACK, NUS_TCP_ESTABLISHED);
    receive(NUS_TCP_ESTABLISHED, NUS_TCP_STATE_FIN | NUS_TCP_STATE_ACK, NUS_TCP_CLOSE_WAIT);
    receive(NUS_TCP_FIN_WAIT_1, NUS_TCP_STATE_ACK, NUS_TCP_FIN_WAIT_2);
    receive(NUS_TCP_FIN_WAIT_1, NUS_TCP_STATE_FIN, NUS_TCP_CLOSING);
    receive(NUS_TCP_FIN_WAIT_1, NUS_TCP_STATE_FIN | NUS_TCP_STATE_ACK, NUS_TCP_TIME_WAIT);
    receive(NUS_TCP_FIN_WAIT_2, NUS_TCP_STATE_FIN, NUS_TCP_TIME_WAIT);
    receive(NUS_TCP_CLOSING, NUS_TCP_STATE_ACK, NUS_TCP_TIME_WAIT);
    receive(NUS_TCP_LAST_ACK, NUS_TCP_STATE_ACK, NUS_TCP_CLOSED);
    receive(NUS_TCP_TIME_WAIT, NUS_TCP_STATE_ACK, NUS_TCP_TIME_WAIT);
    receive(NUS_TCP_ESTABLISHED, NUS_TCP_STATE_RST, NUS_TCP_CLOSED);

    next = NUS_TCP_ESTABLISHED;
    assert(nus_tcp_state_receive(NUS_TCP_CLOSED, NUS_TCP_STATE_SYN, &next) ==
           NUS_TCP_STATE_INVALID_TRANSITION);
    assert(next == NUS_TCP_ESTABLISHED);
    assert(nus_tcp_state_receive(NUS_TCP_LISTEN,
                                 NUS_TCP_STATE_SYN | NUS_TCP_STATE_FIN, &next) ==
           NUS_TCP_STATE_INVALID_ARGUMENT);
    assert(nus_tcp_state_receive(NUS_TCP_ESTABLISHED, 0x200u, &next) ==
           NUS_TCP_STATE_INVALID_ARGUMENT);
    assert(nus_tcp_state_receive(NUS_TCP_ESTABLISHED, NUS_TCP_STATE_RST, NULL) ==
           NUS_TCP_STATE_INVALID_ARGUMENT);
    assert(nus_tcp_state_local(NUS_TCP_ESTABLISHED, NUS_TCP_LOCAL_ACTIVE_OPEN, &next) ==
           NUS_TCP_STATE_INVALID_TRANSITION);
    assert(nus_tcp_state_local(NUS_TCP_ESTABLISHED, (nus_tcp_local_event)99, &next) ==
           NUS_TCP_STATE_INVALID_ARGUMENT);

    puts("[LULUS] TCP connection lifecycle state transitions.");
    return 0;
}
