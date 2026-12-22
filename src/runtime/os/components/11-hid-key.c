#include "11-hid-key.h"
int nus_hid_key_event_valid(nus_hid_key_event e){return e.pressed<=1u&&e.keycode<=0x65u;}
