/* q2_app_dir_fs.h: where this card app lives, for freestanding (no libc) Q2 builds.
 *
 * Q2 Pod 2.x can keep an app in /mnt/mmc/.q2/apps/<id>/ instead of /mnt/mmc/.<id>/ when its
 * q2app says relocatable=1, and it passes the folder in Q2_APP_DIR. Older firmware sets nothing.
 * See https://github.com/DiamondBond/q2-pod/blob/main/docs/apps.md#app-directory
 *
 * Call q2_app_dir_init(argc, argv) first thing in the entry point (other files that include this
 * header without it find the folder from /proc/self/exe). Then
 * q2_app_dir()          this app's folder: Q2_APP_DIR when it holds our program (an app that
 *                       starts us may pass its own), else the program's folder, else the root's.
 * q2_app_path("state")  "<app dir>/state", from a ring of 16 buffers, so a few can be used in
 *                       one call (rename(q2_app_path("x.new"), q2_app_path("x"))).
 *
 * Needs Q2_APP_ID ("example") and the file's raw syscall function, named by Q2FS_SC (default sc),
 * as long f(long n, long a, long b, long c, long d, long e, long f). */
#ifndef Q2_APP_DIR_FS_H
#define Q2_APP_DIR_FS_H

#ifndef Q2_APP_ID
#error "define Q2_APP_ID before including q2_app_dir_fs.h"
#endif
#ifndef Q2_CARD_ROOT
#define Q2_CARD_ROOT "/mnt/mmc"
#endif
#ifndef Q2FS_SC
#define Q2FS_SC sc
#endif

#define Q2FS_OPEN 4005
#define Q2FS_CLOSE 4006
#define Q2FS_READLINK 4085

/* One copy across the program's files (weak), so an init in the entry point serves them all. */
__attribute__((weak)) char q2fs_dir[448];

static __attribute__((unused)) unsigned q2fs_len(const char *s) { unsigned n = 0; while (s[n]) ++n; return n; }

/* dst = a + b (+ c), within cap; 0 if it doesn't fit. */
static __attribute__((unused)) int q2fs_join(char *dst, unsigned cap, const char *a, const char *b, const char *c) {
    unsigned n = 0;
    for (const char *p = a; *p; ++p) { if (n + 1 >= cap) return 0; dst[n++] = *p; }
    for (const char *p = b; *p; ++p) { if (n + 1 >= cap) return 0; dst[n++] = *p; }
    for (const char *p = c ? c : ""; *p; ++p) { if (n + 1 >= cap) return 0; dst[n++] = *p; }
    dst[n] = 0;
    return 1;
}

static __attribute__((unused)) int q2fs_holds_program(const char *dir) {
    char p[512];
    if (!q2fs_join(p, sizeof p, dir, "/q2-" Q2_APP_ID, 0)) return 0;
    long fd = Q2FS_SC(Q2FS_OPEN, (long)p, 0 /* O_RDONLY */, 0, 0, 0, 0);
    if (fd < 0) return 0;
    Q2FS_SC(Q2FS_CLOSE, fd, 0, 0, 0, 0, 0);
    return 1;
}

static __attribute__((unused)) void q2_app_dir_init(int argc, char **argv) {
    char **env = argv ? argv + argc + 1 : 0;
    for (; env && *env; ++env) {
        const char *e = *env, *k = "Q2_APP_DIR=";
        while (*k && *e == *k) ++e, ++k;
        if (!*k && *e && q2fs_len(e) < sizeof q2fs_dir && q2fs_holds_program(e)) {
            q2fs_join(q2fs_dir, sizeof q2fs_dir, e, "", 0);
            break;
        }
    }
    if (!*q2fs_dir) {
        long n = Q2FS_SC(Q2FS_READLINK, (long)"/proc/self/exe", (long)q2fs_dir, sizeof q2fs_dir - 1, 0, 0, 0);
        int ok = 0;
        if (n > 0) {
            q2fs_dir[n] = 0;
            char *slash = 0;
            for (char *p = q2fs_dir; *p; ++p) if (*p == '/') slash = p;
            const char *want = "q2-" Q2_APP_ID, *got = slash ? slash + 1 : "";
            while (*want && *got == *want) ++want, ++got;
            if (slash && slash > q2fs_dir && !*want && !*got) { *slash = 0; ok = 1; }
        }
        if (!ok) q2fs_join(q2fs_dir, sizeof q2fs_dir, Q2_CARD_ROOT "/." Q2_APP_ID, "", 0);
    }
    unsigned l = q2fs_len(q2fs_dir);
    while (l > 1 && q2fs_dir[l - 1] == '/') q2fs_dir[--l] = 0;
}


static __attribute__((unused)) const char *q2_app_dir(void) {
    if (!*q2fs_dir) q2_app_dir_init(0, 0);  /* another file: the program's own folder */
    return q2fs_dir;
}

static __attribute__((unused)) const char *q2_app_path(const char *name) {
    static char ring[16][512];
    static unsigned next;
    char *out = ring[next++ % 16];
    if (!q2fs_join(out, sizeof ring[0], q2_app_dir(), "/", name)) out[0] = 0;
    return out;
}

/* Another app's folder by the firmware's rule: .q2/apps/<id> when its program is there and its
 * q2app says relocatable=1, else /mnt/mmc/.<id>. */
static __attribute__((unused)) const char *q2_other_app_dir(const char *id) {
    static char ring[4][160];
    static unsigned next;
    char *out = ring[next++ % 4], p[200], raw[512];
    if (q2fs_join(out, sizeof ring[0], Q2_CARD_ROOT "/.q2/apps/", id, 0) &&
        q2fs_join(p, sizeof p, out, "/q2-", id)) {
        long fd = Q2FS_SC(Q2FS_OPEN, (long)p, 0, 0, 0, 0, 0);
        if (fd >= 0) {
            Q2FS_SC(Q2FS_CLOSE, fd, 0, 0, 0, 0, 0);
            q2fs_join(p, sizeof p, out, "/q2app", 0);
            fd = Q2FS_SC(Q2FS_OPEN, (long)p, 0, 0, 0, 0, 0);
            long n = fd >= 0 ? Q2FS_SC(4003 /* read */, fd, (long)raw, 510, 0, 0, 0) : 0;
            if (fd >= 0) Q2FS_SC(Q2FS_CLOSE, fd, 0, 0, 0, 0, 0);
            raw[n > 0 ? n : 0] = 0;
            for (char *line = raw; *line;) {
                char *end = line;
                while (*end && *end != '\n') ++end;
                const char *k = "relocatable=1", *q = line;
                while (*k && *q == *k) ++q, ++k;
                if (!*k && (q == end || (*q == '\r' && q + 1 == end))) return out;
                line = *end ? end + 1 : end;
            }
        }
    }
    q2fs_join(out, sizeof ring[0], Q2_CARD_ROOT "/.", id, 0);
    return out;
}

#endif
