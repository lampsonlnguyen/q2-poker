/* Up to eight effects at once, mixed to 44.1 kHz stereo. No ALSA here, so the
 * host tests run it; sfx_worker.c feeds it and plays its output. */
#include "mixer.h"
#include "sfx.h"
#include "wav.h"
#include <stdio.h>
enum { VOICES = 8 };
static struct fx { short *pcm; long frames; int ch; } fx[SFX_COUNT];
static struct voice { int id; long pos; } voice[VOICES];
static float gain = 1;
static int mono, swap;

void mixer_init(const char *dir) {
    for (int id = 1; id < SFX_COUNT; id++) {
        char path[512]; short *pcm; int ch;
        snprintf(path, sizeof path, "%s%s.wav", dir, sfx_files[id]);
        long n = wav_load(path, SFX_RATE, &pcm, &ch);
        if (n > 0) { fx[id].pcm = pcm; fx[id].frames = n; fx[id].ch = ch; }
    }
}
void mixer_settings(float volume, int mono_, int swap_) { gain = volume; mono = mono_; swap = swap_; }
int mixer_loaded(int id) { return id > 0 && id < SFX_COUNT ? (int)fx[id].frames : 0; }
void mixer_event(int id) {
    if (id <= SFX_NONE || id >= SFX_COUNT || !fx[id].pcm) return;
    int slot = 0;
    for (int i = 0; i < VOICES; i++) {
        if (!voice[i].id || (voice[i].id == id && voice[i].pos < SFX_RATE / 20)) { slot = i; break; }   /* free, or a repeat */
        if (voice[i].pos > voice[slot].pos) slot = i;                                                   /* else the oldest */
    }
    voice[slot].id = id; voice[slot].pos = 0;
}
void mixer_render(short *out, int frames) {
    for (int f = 0; f < frames; f++) {
        float o[2] = { 0, 0 };
        for (int i = 0; i < VOICES; i++) {
            struct voice *v = &voice[i];
            if (!v->id) continue;
            const struct fx *e = &fx[v->id];
            o[0] += e->pcm[e->ch * v->pos] / 32768.0f; o[1] += e->pcm[e->ch * v->pos + e->ch - 1] / 32768.0f;
            if (++v->pos >= e->frames) v->id = 0;
        }
        if (mono) o[0] = o[1] = (o[0] + o[1]) * 0.5f;
        for (int c = 0; c < 2; c++) {
            float x = o[swap ? 1 - c : c] * gain;
            x = x > 0.98f ? 0.98f : x < -0.98f ? -0.98f : x;
            out[2 * f + c] = (short)(x * 32767);
        }
    }
}
