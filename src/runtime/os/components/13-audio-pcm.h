#ifndef NUSANTARA_COMPONENT_13_AUDIO_PCM_H
#define NUSANTARA_COMPONENT_13_AUDIO_PCM_H
#include <stddef.h>
#include <stdint.h>
typedef struct { uint32_t sample_rate; uint8_t channels; uint8_t bits_per_sample; size_t buffer_bytes; } nus_pcm_format;
int nus_pcm_format_validate(nus_pcm_format format);
#endif
