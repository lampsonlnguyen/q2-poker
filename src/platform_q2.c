/* MIPS startup and syscall trampoline from Buddy by Diamond Bond.
 * See ../LICENSE.txt. The rest is shared with q2-fish.
 */
#include "game.h"

long sc(long n, long a, long b, long c, long d, long e, long f);
__asm__(".text\n.set noreorder\n.globl sc\nsc:\n"
        "move $2, $4\nmove $4, $5\nmove $5, $6\nmove $6, $7\n"
        "lw $7, 16($29)\nlw $8, 20($29)\nlw $9, 24($29)\n"
        "addiu $29, $29, -32\nsw $8, 16($29)\nsw $9, 20($29)\n"
        "syscall\naddiu $29, $29, 32\n"
        "beqz $7, 1f\nnop\nsubu $2, $0, $2\n1: jr $31\nnop\n"
        ".globl __start\n__start:\n"
        "lw $4, 0($29)\naddiu $5, $29, 4\nli $8, -8\nand $29, $29, $8\naddiu $29, $29, -32\n"
        "jal q2_main\nnop\nmove $4, $2\nli $2, 4246\nsyscall\n1: b 1b\nnop\n.set reorder\n");

#define SYS_read 4003
#define SYS_write 4004
#define SYS_open 4005
#define SYS_close 4006
#define SYS_unlink 4010
#define SYS_rename 4038
#define SYS_getppid 4064
#define SYS_ioctl 4054
#define SYS_mmap 4090
#define SYS_munmap 4091
#define SYS_fsync 4118
#define SYS_bind 4169
#define SYS_recv 4175
#define SYS_socket 4183
#define SYS_poll 4188
#define SYS_clock_gettime 4263
#define SYS_exit_group 4246
#define SYS_fork 4002
#define SYS_execve 4011
#define SYS_kill 4037
#define SYS_wait4 4114
#define SYS_send 4178
#define SYS_socketpair 4184

#define FBIOGET_VSCREENINFO 0x4600
#define FBIOGET_FSCREENINFO 0x4602
#define FBIOPAN_DISPLAY 0x4606
#define O_WRONLY 1
#define O_RDWR 2
#define O_CREAT 0x100
#define O_TRUNC 0x200
#define O_CLOEXEC 0x80000
#define MSG_DONTWAIT 0x40


#define INPUT_SOCKET "/tmp/q2-poker.input.sock"
#define Q2_APP_ID "poker"
#include "q2_app_dir_fs.h"
#define SAVE_FILE q2_app_path("state")
#define SAVE_TEMP q2_app_path("state.new")
static struct game g;
static struct save io;
static u32 frame[WIDTH*HEIGHT];
void *memset(void *dest, int value, __SIZE_TYPE__ n) { unsigned char *p=dest; while(n--) *p++=(unsigned char)value; return dest; }
void *memcpy(void *dest, const void *src, __SIZE_TYPE__ n) { unsigned char *p=dest; const unsigned char *s=src; while(n--) *p++=*s++; return dest; }
static void load(void) {
    int fd=(int)sc(SYS_open,(long)SAVE_FILE,O_CLOEXEC,0,0,0,0);
    if(fd<0) return;
    long n=sc(SYS_read,fd,(long)&io,sizeof io,0,0,0);
    sc(SYS_close,fd,0,0,0,0,0);
    save_unpack(&g,&io,(int)n);
}
/* written beside the old save and renamed over it, so a flat battery never leaves half a file */
static void save(void) {
    save_pack(&g,&io);
    int fd=(int)sc(SYS_open,(long)SAVE_TEMP,O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0644,0,0,0);
    if(fd<0) { g.save_failed=1; return; }
    int ok=sc(SYS_write,fd,(long)&io,sizeof io,0,0,0)==(long)sizeof io && sc(SYS_fsync,fd,0,0,0,0,0)==0;
    if(sc(SYS_close,fd,0,0,0,0,0)) ok=0;
    g.save_failed=!ok || sc(SYS_rename,(long)SAVE_TEMP,(long)SAVE_FILE,0,0,0,0)!=0;
    if(g.save_failed) sc(SYS_unlink,(long)SAVE_TEMP,0,0,0,0,0);
}
static int bind_input(void) {
    struct { unsigned short family; char path[108]; } addr={1,INPUT_SOCKET};
    int fd=(int)sc(SYS_socket,1,1,0,0,0,0);
    if(fd<0) return -1;
    sc(SYS_unlink,(long)INPUT_SOCKET,0,0,0,0,0);
    if(!sc(SYS_bind,fd,(long)&addr,sizeof addr,0,0,0)) return fd;
    sc(SYS_close,fd,0,0,0,0,0); return -1;
}
static u32 millis(void) {
    long now[2]={0,0};
    sc(SYS_clock_gettime,1,(long)now,0,0,0,0);
    return (u32)now[0]*1000u+(u32)now[1]/1000000u;
}
/* ---- sound ----
 * q2app says audio=2: the music player keeps the sound until the game asks for
 * it in /tmp/q2-poker.audio (Options > Sound > Game sounds). Q2 Pod answers by
 * replacing the file with the output device and, on Bluetooth or USB, the
 * volume; "music" gives the sound back. While the game has it, q2-poker-sfx,
 * a small program linked against the Q2's alsa-lib, plays what the game queues. */
#define AUDIO_FILE "/tmp/q2-poker.audio"
#define AUDIO_TEMP "/tmp/q2-poker.audio.new"
#define SFX_WORKER q2_app_path("q2-poker-sfx")
static char **env_vars;
static int audio_caps, sfx_fd=-1, sfx_pid=-1;
static u32 asked_ms;
static const char *given_dev, *given_vol;          /* the output, when we were started with it */
static unsigned read_text(const char *path,char *out,unsigned size) {
    int fd=(int)sc(SYS_open,(long)path,O_CLOEXEC,0,0,0,0);
    if(fd<0) return 0;
    long n=sc(SYS_read,fd,(long)out,size-1,0,0,0);
    sc(SYS_close,fd,0,0,0,0,0);
    unsigned used=n>0?(unsigned)n:0;
    out[used]=0;
    return used;
}
static int has_word(const char *text,const char *word) {
    for(const char *p=text;*p;p++) {
        if(p!=text && p[-1]!=' ' && p[-1]!='\n' && p[-1]!='\t') continue;
        int i=0;
        while(word[i] && p[i]==word[i]) i++;
        if(!word[i] && (!p[i]||p[i]==' '||p[i]=='\n'||p[i]=='\t')) return 1;
    }
    return 0;
}
static void audio_request(const char *what) {
    int fd=(int)sc(SYS_open,(long)AUDIO_TEMP,O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0644,0,0,0);
    if(fd<0) return;
    unsigned n=0; while(what[n]) n++;
    sc(SYS_write,fd,(long)what,n,0,0,0);
    sc(SYS_close,fd,0,0,0,0,0);
    sc(SYS_rename,(long)AUDIO_TEMP,(long)AUDIO_FILE,0,0,0,0);
}
static void sfx_stop(void) {
    if(sfx_fd>=0) { sc(SYS_close,sfx_fd,0,0,0,0,0); sfx_fd=-1; }   /* the worker ends when this closes */
    if(sfx_pid>0) {
        long status=0;
        for(int i=0;i<40;i++) {                                     /* up to 200 ms, then make sure */
            if(sc(SYS_wait4,sfx_pid,(long)&status,1,0,0,0)==sfx_pid) { sfx_pid=-1; return; }
            struct { int fd; short events,revents; } none={-1,0,0};
            sc(SYS_poll,(long)&none,1,5,0,0,0);
        }
        sc(SYS_kill,sfx_pid,9,0,0,0,0);
        sc(SYS_wait4,sfx_pid,(long)&status,0,0,0,0);
        sfx_pid=-1;
    }
}
/* answer: "DEVICE" or "DEVICE VOLUME" */
static int sfx_start(char *answer) {
    char *dev=answer,*vol=0;
    for(char *p=answer;*p;p++) {
        if(*p=='\n'||*p=='\r') { *p=0; break; }
        if(*p==' ' && !vol) { *p=0; vol=p+1; }
    }
    if(!*dev) return 0;
    int fd[2];
    if(sc(SYS_socketpair,1,1,0,(long)fd,0,0)) return 0;        /* AF_UNIX, SOCK_STREAM */
    long pid=sc(SYS_fork,0,0,0,0,0,0);
    if(pid==0) {
        sc(SYS_close,fd[0],0,0,0,0,0);
        char digits[12]; unsigned n=(unsigned)fd[1],i=sizeof digits-1;
        digits[i]=0; do { digits[--i]=(char)('0'+n%10); n/=10; } while(n);
        const char *argv[]={SFX_WORKER,digits+i,dev,vol,0};
        sc(SYS_execve,(long)SFX_WORKER,(long)argv,(long)env_vars,0,0,0);
        sc(SYS_exit_group,127,0,0,0,0,0);
        for(;;) {}
    }
    sc(SYS_close,fd[1],0,0,0,0,0);
    if(pid<0) { sc(SYS_close,fd[0],0,0,0,0,0); return 0; }
    sfx_fd=fd[0]; sfx_pid=(int)pid;
    return 1;
}
static void sound_update(u32 now) {
    int want=game_wants_sound(&g), was=g.audio_status;
    switch(g.audio_status) {
    case AUDIO_UNAVAILABLE: break;
    case AUDIO_FAILED: if(!want) g.audio_status=AUDIO_IDLE; break;   /* switching it off and on tries again */
    case AUDIO_IDLE:
        if(!want) break;
        if(given_dev) {                                      /* ours already: nothing to ask Q2 Pod for */
            char line[96]; unsigned n=0;
            for(const char *p=given_dev;*p&&n<64;p++) line[n++]=*p;
            if(given_vol) { line[n++]=' '; for(const char *p=given_vol;*p&&n<90;p++) line[n++]=*p; }
            line[n]=0;
            g.audio_status=sfx_start(line)?AUDIO_ON:AUDIO_FAILED;
            break;
        }
        if(!audio_caps) { g.audio_status=AUDIO_UNAVAILABLE; break; }
        audio_request("game\n"); asked_ms=now; g.audio_status=AUDIO_ASKING;
        break;
    case AUDIO_ASKING: {
        char answer[96];
        unsigned n=read_text(AUDIO_FILE,answer,sizeof answer);
        if(n && !(answer[0]=='g'&&answer[1]=='a'&&answer[2]=='m'&&answer[3]=='e')) {
            if(want && sfx_start(answer)) g.audio_status=AUDIO_ON;
            else { audio_request("music\n"); g.audio_status=want?AUDIO_FAILED:AUDIO_IDLE; }
        } else if(now-asked_ms>3000u) {                      /* no answer: leave the music alone */
            sc(SYS_unlink,(long)AUDIO_FILE,0,0,0,0,0);
            g.audio_status=AUDIO_FAILED;
        }
        break;
    }
    case AUDIO_ON: {
        long status=0;
        int dead=sfx_pid<=0 || sc(SYS_wait4,sfx_pid,(long)&status,1,0,0,0)==sfx_pid;
        if(dead) sfx_pid=-1;
        if(!want || dead) { sfx_stop(); if(!given_dev) audio_request("music\n"); g.audio_status=dead&&want?AUDIO_FAILED:AUDIO_IDLE; }
        break;
    }
    }
    if(was!=g.audio_status) g.redraw=1;
    if(sfx_fd>=0 && g.n_sfx) sc(SYS_send,sfx_fd,(long)g.sfx,g.n_sfx,0x4040,0,0);  /* MSG_DONTWAIT|MSG_NOSIGNAL */
    g.n_sfx=0;
}
static void show(u32 *fb, unsigned stride) {      /* the panel is portrait: turn the frame */
    for(int x=0;x<WIDTH;x++) {
        u32 *row=fb+(unsigned)x*stride; const u32 *s=frame+x+(HEIGHT-1)*WIDTH;
        for(int y=0;y<HEIGHT;y++,s-=WIDTH) row[y]=*s;
    }
}
int q2_main(int argc, char **argv) {
    env_vars=argv+argc+1;
    q2_app_dir_init(argc, argv);
    unsigned var[40]={0}, fix[17]={0};
    int fb=(int)sc(SYS_open,(long)"/dev/fb0",O_RDWR|O_CLOEXEC,0,0,0,0);
    if(fb<0) return 1;
    if(sc(SYS_ioctl,fb,FBIOGET_VSCREENINFO,(long)var,0,0,0)||sc(SYS_ioctl,fb,FBIOGET_FSCREENINFO,(long)fix,0,0,0)) goto fail;
    unsigned stride=fix[11]/sizeof(u32), front=var[5];
    if(var[0]!=HEIGHT||var[1]!=WIDTH||var[4]||var[6]!=32||var[8]!=16||fix[11]%4||stride<HEIGHT) goto fail;
    unsigned rows=fix[5]/fix[11]; if(rows>var[3]) rows=var[3];
    if(rows<WIDTH||front>rows-WIDTH) goto fail;
    long mapped=sc(SYS_mmap,0,(long)fix[5],3,1,fb,0);
    if(mapped<0 && mapped>=-4095) goto fail;
    u32 *memory=(u32 *)mapped;
    int input=bind_input();
    if(input<0) { sc(SYS_munmap,mapped,(long)fix[5],0,0,0,0); goto fail; }
    long wall[2]={0,0}; sc(SYS_clock_gettime,0,(long)wall,0,0,0,0);
    game_init(&g,millis()*2654435761u^(u32)wall[0]^(u32)wall[1]); load();
    /* Q2 Pod starts an audio=2 game with no arguments. The iPod Classic: Collection store has the
     * sound itself and hands it on: the output device, and off the jack its volume. */
    if(argc>1 && argv[1][0]) { given_dev=argv[1]; given_vol=argc>2&&argv[2][0]?argv[2]:0; g.sound_given=g.sound_on=1; }
    { static char config[32768]; read_text("/mnt/data/config.ini",config,sizeof config); g.wheel_pct=wheel_setting(config); }
    { static char caps[1024]; read_text("/tmp/q2-addon.caps",caps,sizeof caps); audio_caps=has_word(caps,"audio2");
      int w=(int)sc(SYS_open,(long)SFX_WORKER,O_CLOEXEC,0,0,0,0);
      if(w<0) { audio_caps=0; if(argc>1) g.audio_status=AUDIO_UNAVAILABLE; } else sc(SYS_close,w,0,0,0,0,0); }
    sc(SYS_unlink,(long)AUDIO_FILE,0,0,0,0,0);
    long parent=sc(SYS_getppid,0,0,0,0,0,0);
    unsigned visible=front; int pan=rows>=2*WIDTH&&(front==0||front==WIDTH);
    struct { int fd; short events,revents; } p={input,1,0};
    u32 last=millis(); unsigned accum=0; /* in ms*TICK_HZ */
    while(g.state!=ST_EXIT) {
        u32 now=millis(), elapsed=now-last; last=now;
        if(elapsed>200) elapsed=200;
        accum+=elapsed*TICK_HZ;
        while(accum>=1000) { game_tick(&g); accum-=1000; }
        sound_update(now);
        if(sc(SYS_getppid,0,0,0,0,0,0)!=parent) break;       /* what started us is gone: the screen isn't ours */
        if(g.dirty) { g.dirty=0; save(); }
        if(g.state==ST_RESULT) g.redraw=1;                   /* confetti */
        if(g.redraw) {                                       /* still screens cost nothing */
            g.redraw=0; game_render(&g,frame);
            if(pan) {
                unsigned back=visible?0:WIDTH;
                show(memory+back*stride,stride);
                var[5]=back;
                if(!sc(SYS_ioctl,fb,FBIOPAN_DISPLAY,(long)var,0,0,0)) visible=back; else pan=0;
            }
            if(!pan) show(memory+visible*stride,stride);
        }
        long ready=sc(SYS_poll,(long)&p,1,(long)((1000-accum)/TICK_HZ+1),0,0,0);
        if(ready<0 && ready!=-4) break;
        if(ready>0 && (p.revents&1)) {
            for(int i=0;i<16;i++) {
                char msg[64]; long n=sc(SYS_recv,input,(long)msg,sizeof msg-1,MSG_DONTWAIT,0,0);
                if(n<=0) break;
                msg[n]=0; game_input(&g,msg);
                if(g.state==ST_EXIT) break;
            }
        }
    }
    sfx_stop();   /* Q2 Pod gives the music its sound back when the game ends */
    if(g.dirty) save();
    if(visible!=front && sc(SYS_getppid,0,0,0,0,0,0)==parent) { var[5]=front; sc(SYS_ioctl,fb,FBIOPAN_DISPLAY,(long)var,0,0,0); }
    sc(SYS_close,input,0,0,0,0,0); sc(SYS_unlink,(long)INPUT_SOCKET,0,0,0,0,0);
    sc(SYS_munmap,mapped,(long)fix[5],0,0,0,0); sc(SYS_close,fb,0,0,0,0,0);
    return g.state==ST_EXIT?0:1;
fail:
    sc(SYS_close,fb,0,0,0,0,0); return 1;
}
