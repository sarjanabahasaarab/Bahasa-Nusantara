#include "13-audio-pcm.h"
int nus_pcm_format_validate(nus_pcm_format f){
 if(f.sample_rate<8000u||f.sample_rate>192000u)return 0;
 if(f.channels==0u||f.channels>8u)return 0;
 if(f.bits_per_sample!=8u&&f.bits_per_sample!=16u&&f.bits_per_sample!=24u&&f.bits_per_sample!=32u)return 0;
 if(f.buffer_bytes==0u||f.buffer_bytes%((size_t)f.channels*(f.bits_per_sample/8u))!=0u)return 0;
 return 1;
}
