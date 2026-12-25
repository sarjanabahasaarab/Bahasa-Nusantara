#include <assert.h>
#include <stdio.h>
#include "../../src/runtime/os/components/11-hid-key.h"
int main(void){
 nus_hid_key_event storage[3],out={0u,0u,0u};
 nus_hid_key_queue q;
 const nus_hid_key_event a={0x02u,0x04u,1u},b={0u,0xE0u,1u},c={0u,0xE7u,0u},d={0u,0x05u,1u};
 assert(nus_hid_key_event_valid(a)&&nus_hid_key_event_valid(b)&&nus_hid_key_event_valid(c));
 assert(!nus_hid_key_event_valid((nus_hid_key_event){0u,0u,0u}));
 assert(!nus_hid_key_event_valid((nus_hid_key_event){0u,0x01u,1u}));
 assert(!nus_hid_key_event_valid((nus_hid_key_event){0u,0xE8u,1u}));
 assert(!nus_hid_key_event_valid((nus_hid_key_event){0u,0x04u,2u}));
 assert(nus_hid_key_queue_init(NULL,storage,3u)==NUS_HID_KEY_INVALID);
 assert(nus_hid_key_queue_init(&q,NULL,3u)==NUS_HID_KEY_INVALID);
 assert(nus_hid_key_queue_init(&q,storage,0u)==NUS_HID_KEY_INVALID);
 assert(nus_hid_key_queue_init(&q,storage,3u)==NUS_HID_KEY_OK);
 assert(nus_hid_key_queue_count(&q)==0u);
 assert(nus_hid_key_queue_pop(&q,&out)==NUS_HID_KEY_EMPTY);
 assert(nus_hid_key_queue_pop(&q,NULL)==NUS_HID_KEY_INVALID);
 assert(nus_hid_key_queue_push(&q,a)==NUS_HID_KEY_OK);
 assert(nus_hid_key_queue_push(&q,b)==NUS_HID_KEY_OK);
 assert(nus_hid_key_queue_push(&q,c)==NUS_HID_KEY_OK);
 assert(nus_hid_key_queue_count(&q)==3u);
 assert(nus_hid_key_queue_push(&q,d)==NUS_HID_KEY_FULL);
 assert(nus_hid_key_queue_push(&q,(nus_hid_key_event){0u,0u,1u})==NUS_HID_KEY_INVALID);
 assert(nus_hid_key_queue_pop(&q,&out)==NUS_HID_KEY_OK);
 assert(out.modifiers==a.modifiers&&out.keycode==a.keycode&&out.pressed==a.pressed);
 assert(nus_hid_key_queue_push(&q,d)==NUS_HID_KEY_OK);
 assert(nus_hid_key_queue_pop(&q,&out)==NUS_HID_KEY_OK&&out.keycode==b.keycode);
 assert(nus_hid_key_queue_pop(&q,&out)==NUS_HID_KEY_OK&&out.keycode==c.keycode);
 assert(nus_hid_key_queue_pop(&q,&out)==NUS_HID_KEY_OK&&out.keycode==d.keycode);
 assert(nus_hid_key_queue_pop(&q,&out)==NUS_HID_KEY_EMPTY);
 puts("[LULUS] HID key usage validation and bounded event queue.");return 0;
}
