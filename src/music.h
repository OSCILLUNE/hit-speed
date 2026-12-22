#ifndef OSCILLUNE_PSX_MUSIC_H
#define OSCILLUNE_PSX_MUSIC_H
#include <stdint.h>
extern const uint32_t music_duration_ms[6];
void music_init(void);
void music_play(unsigned k);
void music_stop(void);
void music_pause(int paused);
void music_set_level(unsigned level);
void sfx_set_level(unsigned level);
void music_tick(void);  /* call once per VBlank, not once per rendered frame */
void splash_driveby_start(void);
void splash_driveby_stop(void);
void music_begin_outro(void);
void music_outro_gain(unsigned level);
#endif
