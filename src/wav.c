/* WAV reading for q2-poker-sfx: see wav.h. Plain POSIX and libc. */
#define _GNU_SOURCE
#include "wav.h"
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static unsigned le16(const unsigned char *p) { return p[0] | p[1] << 8; }
static unsigned le32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }

static int read_all(int fd, void *buf, long n) {
    char *p = buf;
    while (n > 0) {
        long r = read(fd, p, (size_t)n);
        if (r <= 0) return -1;
        p += r; n -= r;
    }
    return 0;
}

int wav_open(struct wav *w, const char *path) {
    memset(w, 0, sizeof *w);
    w->fd = open(path, O_RDONLY | O_CLOEXEC);
    if (w->fd < 0) return -1;
    unsigned char h[12];
    if (read_all(w->fd, h, 12) || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) goto bad;
    int have_fmt = 0;
    long at = 12;
    for (;;) {
        unsigned char c[8];
        if (read_all(w->fd, c, 8)) goto bad;
        unsigned size = le32(c + 4);
        at += 8;
        if (!memcmp(c, "fmt ", 4)) {
            unsigned char f[40] = {0};
            if (size < 16 || read_all(w->fd, f, size < sizeof f ? size : sizeof f)) goto bad;
            unsigned tag = le16(f);
            w->channels = (int)le16(f + 2);
            w->rate = (int)le32(f + 4);
            w->bits = (int)le16(f + 14);
            if (tag == 0xfffe && size >= 26) tag = le16(f + 24);      /* WAVE_FORMAT_EXTENSIBLE: the sub-format */
            if (tag == 3 && w->bits == 32) w->is_float = 1;
            else if (tag != 1 || (w->bits != 8 && w->bits != 16 && w->bits != 24 && w->bits != 32)) goto bad;
            if (w->channels < 1 || w->channels > 8 || w->rate < 4000 || w->rate > 192000) goto bad;
            w->frame_bytes = w->channels * w->bits / 8;
            have_fmt = 1;
        } else if (!memcmp(c, "data", 4)) {
            if (!have_fmt) goto bad;
            w->data_start = at;
            w->frames = size / (unsigned)w->frame_bytes;
            long end = lseek(w->fd, 0, SEEK_END);                     /* a short file: what is there */
            if (end > at && (end - at) / w->frame_bytes < w->frames) w->frames = (end - at) / w->frame_bytes;
            if (w->frames <= 0) goto bad;
            lseek(w->fd, at, SEEK_SET);
            return 0;
        }
        at += size + (size & 1);
        if (lseek(w->fd, at, SEEK_SET) != at) goto bad;
    }
bad:
    close(w->fd);
    w->fd = -1;
    return -1;
}

static float sample(const unsigned char *p, const struct wav *w) {
    switch (w->bits) {
    case 8: return ((int)p[0] - 128) / 128.0f;
    case 16: return (short)le16(p) / 32768.0f;
    case 24: return (int)(le32(p - 1) & 0xffffff00u) / 2147483648.0f;     /* p-1: read 4, drop the byte below */
    default:
        if (w->is_float) { union { unsigned u; float f; } v = { le32(p) }; return v.f; }
        return (int)le32(p) / 2147483648.0f;
    }
}

int wav_read(struct wav *w, float *lr, int frames) {
    if (w->fd < 0) return 0;
    if (frames > w->frames - w->pos) frames = (int)(w->frames - w->pos);
    if (frames <= 0) return 0;
    static unsigned char buf[8192 + 4];
    int done = 0;
    while (done < frames) {
        int n = frames - done, max = 8192 / w->frame_bytes;
        if (n > max) n = max;
        if (read_all(w->fd, buf + 4, (long)n * w->frame_bytes)) break;
        for (int i = 0; i < n; i++) {
            const unsigned char *f = buf + 4 + i * w->frame_bytes;
            float l = sample(f, w), r = w->channels > 1 ? sample(f + w->bits / 8, w) : l;
            if (l != l || l > 4 || l < -4) l = 0;                          /* NaN or wild float */
            if (r != r || r > 4 || r < -4) r = 0;
            lr[2 * (done + i)] = l;
            lr[2 * (done + i) + 1] = r;
        }
        done += n;
    }
    w->pos += done;
    return done;
}

void wav_seek(struct wav *w, long frame) {
    if (w->fd < 0) return;
    if (frame < 0) frame = 0;
    if (frame > w->frames) frame = w->frames;
    w->pos = frame;
    lseek(w->fd, w->data_start + frame * w->frame_bytes, SEEK_SET);
}

void wav_close(struct wav *w) {
    if (w->fd >= 0) close(w->fd);
    w->fd = -1;
}

long wav_load(const char *path, int rate, short **pcm, int *channels) {
    struct wav w;
    *pcm = 0;
    if (wav_open(&w, path)) return -1;
    if (w.frames > 60L * w.rate) { wav_close(&w); return -1; }            /* an effect, not a song */
    float *src = malloc((size_t)w.frames * 2 * sizeof *src);
    if (!src) { wav_close(&w); return -1; }
    long n = 0;
    int got;
    while ((got = wav_read(&w, src + 2 * n, 4096)) > 0) n += got;
    int ch = w.channels > 1 ? 2 : 1, in_rate = w.rate;
    wav_close(&w);
    if (n <= 0) { free(src); return -1; }
    long out_n = (long)((double)n * rate / in_rate);
    if (out_n < 1) out_n = 1;
    short *out = malloc((size_t)out_n * ch * sizeof *out);
    if (!out) { free(src); return -1; }
    double step = (double)in_rate / rate;
    for (long i = 0; i < out_n; i++) {                                     /* linear resampling */
        double x = i * step;
        long k = (long)x;
        float t = (float)(x - k);
        long k1 = k + 1 < n ? k + 1 : k;
        for (int c = 0; c < ch; c++) {
            float v = src[2 * k + c] * (1 - t) + src[2 * k1 + c] * t;
            v = v > 1 ? 1 : v < -1 ? -1 : v;
            out[i * ch + c] = (short)(v * 32767);
        }
    }
    free(src);
    *pcm = out;
    *channels = ch;
    return out_n;
}
