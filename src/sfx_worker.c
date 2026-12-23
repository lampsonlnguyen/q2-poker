/* q2-poker-sfx: the sound worker. The game itself stays a static program with
 * no libc; sound needs alsa-lib, so this small program, linked against the
 * Q2's own glibc and libasound, runs beside it while the game has the sound.
 *
 *   q2-poker-sfx FD DEVICE [VOLUME]
 *
 * FD is a socket from the game: each byte is an effect
 * (sfx.h), mixed by mixer.c from the WAV files in sound/ beside this
 * program; the worker ends when the game closes it (or dies). DEVICE and VOLUME are Q2
 * Pod's answer to the game's audio request, opened as Q2 Pod's docs
 * (internals.md, "A game with the sound") lay out: "usb" is the card
 * /proc/asound/cards lists as USB-Audio; the open is retried while the
 * player lets go of the PCM (2 s on the jack, 5 s elsewhere, plus up to 5 s
 * at set_params off the jack); on the jack the DAC's PCM mode and mute are
 * cleared after the open and the mute set again at the end; VOLUME "NN" is
 * applied as hciplayer's soft volume, "hNN" is the DAC's (unity here).
 * Mono Audio and Swap L/R (/tmp/q2mono, /tmp/q2swap, an int each) are
 * applied to the output, read at the start and once a second. */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
#include "mixer.h"
#include "sfx.h"

/* The alsa-lib calls used, declared here so the build needs only libasound.so. */
typedef struct _snd_pcm snd_pcm_t;
int snd_pcm_open(snd_pcm_t **pcm, const char *name, int stream, int mode);
int snd_pcm_set_params(snd_pcm_t *pcm, int format, int access, unsigned channels, unsigned rate,
                       int soft_resample, unsigned latency_us);
long snd_pcm_writei(snd_pcm_t *pcm, const void *buf, unsigned long frames);
int snd_pcm_recover(snd_pcm_t *pcm, int err, int silent);
int snd_pcm_drop(snd_pcm_t *pcm);
int snd_pcm_close(snd_pcm_t *pcm);
enum { PCM_PLAYBACK = 0, FORMAT_S16_LE = 2, ACCESS_RW_INTERLEAVED = 3 };

#define DAC "/dev/shanling_dac"
#define DAC_PCM 0xc0044d1bu
#define DAC_MUTE 0xc0044d1fu
enum { PERIOD = 256 };

static int read_int_file(const char *path) {
    int v = 0, fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd >= 0) { if (read(fd, &v, sizeof v) != sizeof v) v = 0; close(fd); }
    return v;
}

static void dac_set(unsigned long request, int value) {
    int fd = open(DAC, O_RDWR | O_CLOEXEC);
    if (fd >= 0) { ioctl(fd, request, &value); close(fd); }
}

/* "usb": the card /proc/asound/cards lists as "N [id]: USB-Audio - name" */
static const char *usb_device(char *out) {
    char cards[2048];
    int fd = open("/proc/asound/cards", O_RDONLY | O_CLOEXEC), n = fd >= 0 ? (int)read(fd, cards, sizeof cards - 1) : 0;
    if (fd >= 0) close(fd);
    cards[n > 0 ? n : 0] = 0;
    char *p = strstr(cards, ": USB-Audio - ");
    if (!p) return "plughw:1,0";
    while (p > cards && p[-1] != '\n') p--;
    int card = atoi(p);
    memcpy(out, "plughw:", 7);
    out[7] = (char)('0' + card % 10);
    memcpy(out + 8, ",0", 3);
    return out;
}

/* hciplayer's soft volume: 0.1 + 0.018 (v - 50) from 50 up, v * 0.002 below, 1 at 100 */
static float soft_gain(const char *volume) {
    if (!volume || !*volume || *volume == 'h') return 1;
    int v = atoi(volume);
    if (v <= 0) return 0;
    if (v >= 100) return 1;
    return v < 50 ? v * 0.002f : (18 * v - 800) / 1000.0f;
}

int main(int argc, char **argv) {
    if (argc < 3) return 1;
    int fd = atoi(argv[1]);
    char usb[16];
    const char *dev = argv[2];
    if (!strcmp(dev, "usb")) dev = usb_device(usb);
    int jack = !strcmp(dev, "plughw:0,0");
    float gain = soft_gain(argc > 3 ? argv[3] : 0);

    char sound[256];                                       /* sound/ beside this program */
    snprintf(sound, sizeof sound, "%s", argv[0]);
    char *slash = strrchr(sound, '/');
    if (slash) slash[1] = 0; else sound[0] = 0;
    strncat(sound, "sound/", sizeof sound - strlen(sound) - 1);
    mixer_init(sound);
    mixer_settings(gain, read_int_file("/tmp/q2mono"), read_int_file("/tmp/q2swap"));

    snd_pcm_t *pcm = 0;
    int err = -1;
    for (int i = 0; i < (jack ? 20 : 50); i++) {
        if (!(err = snd_pcm_open(&pcm, dev, PCM_PLAYBACK, 0))) break;
        pcm = 0;
        usleep(100000);
    }
    if (err) return 2;
    for (int i = 0; ; i++) {
        err = snd_pcm_set_params(pcm, FORMAT_S16_LE, ACCESS_RW_INTERLEAVED, 2, SFX_RATE, 1, 4 * PERIOD * 1000000 / SFX_RATE);
        if (err != -EBUSY || jack || i >= 49) break;
        usleep(100000);
    }
    if (err) { snd_pcm_close(pcm); return 3; }
    if (jack) { dac_set(DAC_PCM, 0); dac_set(DAC_MUTE, 0); }

    short out[PERIOD * 2];
    pid_t parent = getppid();
    for (unsigned pass = 0; ; pass++) {
        unsigned char ev[64];
        long n;
        while ((n = recv(fd, ev, sizeof ev, MSG_DONTWAIT)) > 0)
            for (long i = 0; i < n; i++) mixer_event(ev[i]);
        if (n == 0 || (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)) break;   /* game closed it */
        if (!(pass % 172)) {                                   /* about a second */
            if (getppid() != parent) break;                    /* the game died */
            mixer_settings(gain, read_int_file("/tmp/q2mono"), read_int_file("/tmp/q2swap"));
        }
        mixer_render(out, PERIOD);
        long w = snd_pcm_writei(pcm, out, PERIOD);             /* blocks: paces the loop */
        if (w < 0 && snd_pcm_recover(pcm, (int)w, 1) < 0) break;
    }
    snd_pcm_drop(pcm);
    snd_pcm_close(pcm);
    if (jack) dac_set(DAC_MUTE, 1);
    close(fd);
    return 0;
}
