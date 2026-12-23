#pragma once
/* The sound worker's mixer: effects from the WAV files in sound_dir ("…/sound/"). */
void mixer_init(const char *sound_dir);
void mixer_settings(float volume, int mono, int swap);
void mixer_event(int byte);                    /* one byte from the game (sfx.h) */
void mixer_render(short *stereo, int frames);  /* 44.1 kHz */
int mixer_loaded(int id);                      /* frames of an effect, 0 if its file is missing */
