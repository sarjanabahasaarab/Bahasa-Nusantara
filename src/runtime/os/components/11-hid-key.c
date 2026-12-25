#include "11-hid-key.h"
static int queue_valid(const nus_hid_key_queue *q){return q!=0&&q->events!=0&&q->capacity!=0u&&q->head<q->capacity&&q->count<=q->capacity;}
int nus_hid_key_event_valid(nus_hid_key_event e){return e.pressed<=1u&&e.keycode>=0x04u&&e.keycode<=0xE7u;}
nus_hid_key_status nus_hid_key_queue_init(nus_hid_key_queue *q,nus_hid_key_event *storage,size_t capacity){
 if(!q||!storage||capacity==0u)return NUS_HID_KEY_INVALID;
 q->events=storage;q->capacity=capacity;q->head=0u;q->count=0u;return NUS_HID_KEY_OK;
}
nus_hid_key_status nus_hid_key_queue_push(nus_hid_key_queue *q,nus_hid_key_event e){
 size_t tail;if(!queue_valid(q)||!nus_hid_key_event_valid(e))return NUS_HID_KEY_INVALID;
 if(q->count==q->capacity)return NUS_HID_KEY_FULL;
 if(q->count>=q->capacity-q->head)tail=q->count-(q->capacity-q->head);else tail=q->head+q->count;
 q->events[tail]=e;q->count++;return NUS_HID_KEY_OK;
}
nus_hid_key_status nus_hid_key_queue_pop(nus_hid_key_queue *q,nus_hid_key_event *e){
 if(!queue_valid(q)||!e)return NUS_HID_KEY_INVALID;
 if(q->count==0u)return NUS_HID_KEY_EMPTY;
 *e=q->events[q->head];q->head++;if(q->head==q->capacity)q->head=0u;q->count--;return NUS_HID_KEY_OK;
}
size_t nus_hid_key_queue_count(const nus_hid_key_queue *q){return queue_valid(q)?q->count:0u;}
