#pragma once
/* A small WAV reader for the sound worker (and the host tests): PCM 8, 16,
 * 24 or 32-bit, or 32-bit float, mono or stereo (more channels: the first
 * two), any rate. Frames come out as float stereo, -1..1. */
struct wav {
    int fd, channels, bits, is_float, rate, frame_bytes;
    long data_start, frames, pos;          /* pos: the next frame */
};

int wav_open(struct wav *w, const char *path);           /* 0 ok, -1 not a WAV we read */
int wav_read(struct wav *w, float *lr, int frames);       /* stereo frames read; 0 at the end */
void wav_seek(struct wav *w, long frame);
void wav_close(struct wav *w);
/* the whole file at `rate`, as signed 16-bit (mono if the file is, else
 * stereo): returns the frame count, or -1; *channels is 1 or 2; free() it */
long wav_load(const char *path, int rate, short **pcm, int *channels);
