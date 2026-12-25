#include "tcp-state.h"

#define NUS_TCP_CONTROL_FLAGS ((uint16_t)(NUS_TCP_STATE_FIN | NUS_TCP_STATE_SYN | NUS_TCP_STATE_RST | NUS_TCP_STATE_ACK))

int nus_tcp_state_valid(nus_tcp_state state)
{
    return state >= NUS_TCP_CLOSED && state <= NUS_TCP_TIME_WAIT;
}

nus_tcp_state_status nus_tcp_state_local(nus_tcp_state current,
                                         nus_tcp_local_event event,
                                         nus_tcp_state *next)
{
    if (next == 0 || !nus_tcp_state_valid(current))
        return NUS_TCP_STATE_INVALID_ARGUMENT;

    switch (event) {
    case NUS_TCP_LOCAL_PASSIVE_OPEN:
        if (current != NUS_TCP_CLOSED)
            return NUS_TCP_STATE_INVALID_TRANSITION;
        *next = NUS_TCP_LISTEN;
        return NUS_TCP_STATE_OK;
    case NUS_TCP_LOCAL_ACTIVE_OPEN:
        if (current != NUS_TCP_CLOSED)
            return NUS_TCP_STATE_INVALID_TRANSITION;
        *next = NUS_TCP_SYN_SENT;
        return NUS_TCP_STATE_OK;
    case NUS_TCP_LOCAL_CLOSE:
        switch (current) {
        case NUS_TCP_LISTEN:
        case NUS_TCP_SYN_SENT:
            *next = NUS_TCP_CLOSED;
            return NUS_TCP_STATE_OK;
        case NUS_TCP_SYN_RECEIVED:
        case NUS_TCP_ESTABLISHED:
            *next = NUS_TCP_FIN_WAIT_1;
            return NUS_TCP_STATE_OK;
        case NUS_TCP_CLOSE_WAIT:
            *next = NUS_TCP_LAST_ACK;
            return NUS_TCP_STATE_OK;
        default:
            return NUS_TCP_STATE_INVALID_TRANSITION;
        }
    case NUS_TCP_LOCAL_TIMEOUT:
        if (current == NUS_TCP_CLOSED)
            return NUS_TCP_STATE_INVALID_TRANSITION;
        *next = NUS_TCP_CLOSED;
        return NUS_TCP_STATE_OK;
    default:
        return NUS_TCP_STATE_INVALID_ARGUMENT;
    }
}

nus_tcp_state_status nus_tcp_state_receive(nus_tcp_state current,
                                           uint16_t flags,
                                           nus_tcp_state *next)
{
    uint16_t control;

    if (next == 0 || !nus_tcp_state_valid(current))
        return NUS_TCP_STATE_INVALID_ARGUMENT;
    if ((flags & (uint16_t)~NUS_TCP_CONTROL_FLAGS) != 0u)
        return NUS_TCP_STATE_INVALID_ARGUMENT;
    control = (uint16_t)(flags & NUS_TCP_CONTROL_FLAGS);
    if ((control & (NUS_TCP_STATE_SYN | NUS_TCP_STATE_FIN)) ==
        (NUS_TCP_STATE_SYN | NUS_TCP_STATE_FIN))
        return NUS_TCP_STATE_INVALID_ARGUMENT;

    /* RST aborts an extant connection; CLOSED remains CLOSED. */
    if ((control & NUS_TCP_STATE_RST) != 0u) {
        if (current == NUS_TCP_CLOSED)
            return NUS_TCP_STATE_INVALID_TRANSITION;
        *next = NUS_TCP_CLOSED;
        return NUS_TCP_STATE_OK;
    }

    switch (current) {
    case NUS_TCP_LISTEN:
        if (control == NUS_TCP_STATE_SYN) {
            *next = NUS_TCP_SYN_RECEIVED;
            return NUS_TCP_STATE_OK;
        }
        return NUS_TCP_STATE_INVALID_TRANSITION;

    case NUS_TCP_SYN_SENT:
        if ((control & (NUS_TCP_STATE_SYN | NUS_TCP_STATE_ACK)) ==
            (NUS_TCP_STATE_SYN | NUS_TCP_STATE_ACK)) {
            *next = NUS_TCP_ESTABLISHED;
            return NUS_TCP_STATE_OK;
        }
        if (control == NUS_TCP_STATE_SYN) {
            *next = NUS_TCP_SYN_RECEIVED; /* simultaneous open */
            return NUS_TCP_STATE_OK;
        }
        return NUS_TCP_STATE_INVALID_TRANSITION;

    case NUS_TCP_SYN_RECEIVED:
        if ((control & NUS_TCP_STATE_ACK) != 0u &&
            (control & (NUS_TCP_STATE_SYN | NUS_TCP_STATE_FIN)) == 0u) {
            *next = NUS_TCP_ESTABLISHED;
            return NUS_TCP_STATE_OK;
        }
        return NUS_TCP_STATE_INVALID_TRANSITION;

    case NUS_TCP_ESTABLISHED:
        if ((control & NUS_TCP_STATE_FIN) != 0u) {
            *next = NUS_TCP_CLOSE_WAIT;
            return NUS_TCP_STATE_OK;
        }
        if (control == NUS_TCP_STATE_ACK || control == 0u) {
            *next = NUS_TCP_ESTABLISHED;
            return NUS_TCP_STATE_OK;
        }
        return NUS_TCP_STATE_INVALID_TRANSITION;

    case NUS_TCP_FIN_WAIT_1:
        if ((control & NUS_TCP_STATE_FIN) != 0u) {
            *next = ((control & NUS_TCP_STATE_ACK) != 0u)
                        ? NUS_TCP_TIME_WAIT : NUS_TCP_CLOSING;
            return NUS_TCP_STATE_OK;
        }
        if ((control & NUS_TCP_STATE_ACK) != 0u) {
            *next = NUS_TCP_FIN_WAIT_2;
            return NUS_TCP_STATE_OK;
        }
        return NUS_TCP_STATE_INVALID_TRANSITION;

    case NUS_TCP_FIN_WAIT_2:
        if ((control & NUS_TCP_STATE_FIN) != 0u) {
            *next = NUS_TCP_TIME_WAIT;
            return NUS_TCP_STATE_OK;
        }
        if (control == NUS_TCP_STATE_ACK || control == 0u) {
            *next = NUS_TCP_FIN_WAIT_2;
            return NUS_TCP_STATE_OK;
        }
        return NUS_TCP_STATE_INVALID_TRANSITION;

    case NUS_TCP_CLOSING:
        if ((control & NUS_TCP_STATE_ACK) != 0u) {
            *next = NUS_TCP_TIME_WAIT;
            return NUS_TCP_STATE_OK;
        }
        return NUS_TCP_STATE_INVALID_TRANSITION;

    case NUS_TCP_CLOSE_WAIT:
        if (control == NUS_TCP_STATE_ACK || control == 0u) {
            *next = NUS_TCP_CLOSE_WAIT;
            return NUS_TCP_STATE_OK;
        }
        return NUS_TCP_STATE_INVALID_TRANSITION;

    case NUS_TCP_LAST_ACK:
        if ((control & NUS_TCP_STATE_ACK) != 0u) {
            *next = NUS_TCP_CLOSED;
            return NUS_TCP_STATE_OK;
        }
        return NUS_TCP_STATE_INVALID_TRANSITION;

    case NUS_TCP_TIME_WAIT:
        *next = NUS_TCP_TIME_WAIT;
        return NUS_TCP_STATE_OK;

    case NUS_TCP_CLOSED:
    default:
        return NUS_TCP_STATE_INVALID_TRANSITION;
    }
}
