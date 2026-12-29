/* ThreadManForUser and friends on pthreads or the optional SDL scheduler (port step 4b, docs/port_survey.md).

   The PSP is single-core with a strict priority scheduler, and the game relies on it (ehscript_yield_to: wake the
   main thread, which preempts the scene thread and suspends it). Model: one global lock is the CPU. A thread runs
   only while it holds the lock; it gives the lock up only in a blocking call, and it returns from one only when it
   is the highest-priority ready, not suspended thread (lowest number). A call that readies a higher-priority thread
   (signal, set, wakeup, start, resume) yields at once, as the PSP preempts.
   ponytail: global lock + one condition variable broadcast on every change (O(threads) per wakeup, fine for ~10
   threads); timers do not preempt a running thread, a delay that expired is seen at the next scheduling point. */
#define _GNU_SOURCE
#ifdef HOST_SDL_KERNEL
#include <SDL3/SDL.h>
#include <setjmp.h>
#if defined(__GLIBC__)
#include <malloc.h>
#endif
#else
#include <malloc.h>
#include <pthread.h>
#include <signal.h>
#include <sys/time.h>
#include <unistd.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../../include/host_pointer.h"   /* this way round for the builds without -iquote include (tests/portable-audio) */

#define ERR_TIMEOUT 0x800201A8
#define ERR_NOMSG 0x800201B2
#define ERR_UID 0x800200CB

#ifndef HOST_SDL_KERNEL
void *__libc_malloc(size_t n);
void *__libc_memalign(size_t align, size_t n);
void __libc_free(void *p);
#define block_alloc __libc_memalign
#define block_free __libc_free
#else
#define block_alloc SDL_aligned_alloc
#define block_free SDL_aligned_free
#endif
void host_gfx_release(void);
void host_audio_finish_capture(void);
unsigned int host_buttons(void);

typedef int (*Entry)(unsigned int args, void *argp);

typedef struct Thr Thr;
struct Thr {
    int used, prio, suspended, done, status, wakeups;
    int (*pred)(Thr *);              /* waiting: the condition that readies it; 0 = running or ready */
    long long deadline;              /* waiting: give up (or, for a delay, be ready) at this time; 0 = never */
    void *obj;
    unsigned int bits;
    int mode;
    Entry entry;
    unsigned int args;
    void *argp;
#ifndef HOST_SDL_KERNEL
    pthread_t pt;
#endif
    char name[32];
};

typedef struct { int used, count, max; } Sema;
typedef struct { int used; unsigned int bits, init; char name[32]; } Evf;
typedef struct { int used; void **head, **tail; } Mbx;
typedef struct { int used; unsigned int size; void *ptr; } Block;   /* Fpl, Vpl, partition memory */

#define NTHR 64
#define NOBJ 256
static Thr thr[NTHR];
static Sema sema[NOBJ];
static Evf evf[NOBJ];
static Mbx mbx[NOBJ];
static Block blk[NOBJ];
/* uids: kind * 0x1000 + index (index 0 unused) */
enum { K_THR = 1, K_SEMA, K_EVF, K_MBX, K_BLK, K_CB };

#ifdef HOST_SDL_KERNEL
static SDL_Mutex *cpu;
static SDL_Condition *cv;
#ifdef _MSC_VER
#define HOST_LOCAL __declspec(thread)
#else
#define HOST_LOCAL __thread
#endif
static HOST_LOCAL Thr *self;
/* A guest exit must return through the SDL thread entry so SDL can clean up TLS. */
static HOST_LOCAL jmp_buf exit_point;
static void lock_cpu(void) { SDL_LockMutex(cpu); }
static void unlock_cpu(void) { SDL_UnlockMutex(cpu); }
static void notify_threads(void) { SDL_BroadcastCondition(cv); }
static void wait_for_change(void) { SDL_WaitCondition(cv, cpu); }
#else
static pthread_mutex_t cpu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static __thread Thr *self;
static void lock_cpu(void) { pthread_mutex_lock(&cpu); }
static void unlock_cpu(void) { pthread_mutex_unlock(&cpu); }
static void notify_threads(void) { pthread_cond_broadcast(&cv); }
static void wait_for_change(void) { pthread_cond_wait(&cv, &cpu); }
#endif
static long long t0;
static long long vb_t0_us;   /* vblank clock anchor (see host_set_speed) */
static int trace_sched;   /* env TAGFORCE_TRACE_SCHED: log every switch */
static int trace_pad;     /* env TAGFORCE_TRACE_PAD: pad poll count against time and frames (for TAGFORCE_PAD) */

long long host_now_us(void)
{
#ifdef HOST_SDL_KERNEL
    return (long long)(SDL_GetTicksNS() / 1000);
#else
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
#endif
}

static void *obj(int uid, int kind, void *base, int size)
{
    int i = uid & 0xFFF;

    if (uid >> 12 != kind || i == 0 || i >= (kind == K_THR ? NTHR : NOBJ) || !*(int *)((char *)base + i * size))
        return 0;
    return (char *)base + i * size;
}
#define OBJ(uid, kind, arr) obj(uid, kind, arr, sizeof arr[0])

static int alloc(int kind, void *base, int size, int n)
{
    int i;

    for (i = 1; i < n; i++) {
        int *u = (int *)((char *)base + i * size);
        if (!*u) {
            memset(u, 0, size);
            *u = 1;
            return kind << 12 | i;
        }
    }
    fprintf(stderr, "kernel: out of objects (kind %d)\n", kind);
    abort();
}
#define ALLOC(kind, arr) alloc(kind, arr, sizeof arr[0], sizeof arr / sizeof arr[0])

static int ready_at(Thr *t, long long now)
{
    if (!t->used || t->done || t->suspended)
        return 0;
    if (!t->pred)
        return 1;
    return t->pred(t) || (t->deadline && now >= t->deadline);
}

static int ready(Thr *t) { return ready_at(t, host_now_us()); }

/* the thread that should hold the CPU: the highest priority ready one, the current one on ties */
static Thr *best(void)
{
    Thr *b = ready(self) ? self : 0;
    int i;

    for (i = 1; i < NTHR; i++)
        if (&thr[i] != self && ready(&thr[i]) && (!b || thr[i].prio < b->prio))
            b = &thr[i];
    return b;
}

/* blocks until pred holds (or the deadline passes) and this thread is the one to run; returns 0, or ERR_TIMEOUT */
static int block(int (*pred)(Thr *), long long deadline)
{
    Thr *me = self;
    int r;

    me->pred = pred;
    me->deadline = deadline;
    host_gfx_release();   /* another thread may draw next (window.c) */
    notify_threads();
    for (;;) {
        /* one clock read for both tests: with two, a deadline expiring between them put the thread in the untimed
           wait below while it was already ready; the others then saw it as the best thread and waited for it too
           (the "frames stop" hang of step 5a, found in step 7a with the SIGUSR1 dump and gdb) */
        long long now = host_now_us();

        if (ready_at(me, now) && best() == me)
            break;
        if (me->deadline && !me->pred(me) && now < me->deadline) {
#ifdef HOST_SDL_KERNEL
            /* SDL waits in milliseconds. Round up and recheck the original deadline. */
            SDL_WaitConditionTimeout(cv, cpu, (Sint32)((me->deadline - now + 999) / 1000));
#else
            struct timespec ts;
            long long d = me->deadline - now + 1;

            clock_gettime(CLOCK_REALTIME, &ts);
            ts.tv_sec += d / 1000000;
            ts.tv_nsec += d % 1000000 * 1000;
            if (ts.tv_nsec >= 1000000000) {
                ts.tv_sec++;
                ts.tv_nsec -= 1000000000;
            }
            pthread_cond_timedwait(&cv, &cpu, &ts);
#endif
        } else {
            wait_for_change();
        }
    }
    r = pred(me) ? 0 : (int)ERR_TIMEOUT;
    if (trace_sched)
        fprintf(stderr, "sched %lld: run %s\n", host_now_us() - t0, me->name);
    me->pred = 0;
    me->deadline = 0;
    return r;
}

static int p_true(Thr *t) { return 1; }
static int p_false(Thr *t) { return 0; }

/* after readying another thread: give it the CPU if it outranks this one */
static void preempt(void)
{
    notify_threads();
    if (best() != self)
        block(p_true, 0);
}

static long long deadline_of(unsigned int *timeout)
{
    return timeout ? host_now_us() + (*timeout ? *timeout : 1) : 0;
}

/* --- threads --- */

static int kernel_init(void);
extern int crt0_thread_prio;   /* user_main's priority (BOOT data) */

#ifdef HOST_SDL_KERNEL
int host_scheduler_run(void (*entry)(void))
{
    if (!entry || !kernel_init())
        return 1;
    if (setjmp(exit_point) == 0) {
        entry();
        unlock_cpu();
    }
    return 0;
}
#endif

#ifdef HOST_SDL_VIDEO
#include "video/dispatch.h"
extern void __real_main(void);

static void start_game(void)
{
#ifdef HOST_SDL_KERNEL
    if (host_scheduler_run(__real_main))
        fprintf(stderr, "kernel: scheduler initialization failed\n");
#else
    kernel_init();
    __real_main();
#endif
}

int __wrap_main(void)
{
    return host_video_loop(start_game);
}
#elif !defined(HOST_SDL_KERNEL)
__attribute__((constructor)) static void start_kernel(void) { kernel_init(); }
#endif
static int kernel_init(void)
{
#ifdef HOST_SDL_KERNEL
    cpu = SDL_CreateMutex();
    cv = SDL_CreateCondition();
    if (!cpu || !cv) {
        SDL_DestroyCondition(cv);
        SDL_DestroyMutex(cpu);
        return 0;
    }
#endif
    t0 = host_now_us();
    vb_t0_us = t0;
#if defined(__GLIBC__)
    /* every allocation from the brk heap, below 0x80000000: the game keeps addresses in 31-bit fields (HeapEnt) */
    mallopt(M_MMAP_MAX, 0);
#endif
    trace_sched = getenv("TAGFORCE_TRACE_SCHED") != 0;
    trace_pad = getenv("TAGFORCE_TRACE_PAD") != 0;
    lock_cpu();
    thr[1].used = 1;
    thr[1].prio = crt0_thread_prio;
    strcpy(thr[1].name, "user_main");
    self = &thr[1];
    return 1;
}

static void thread_end(int status)
{
    self->done = 1;
    self->status = status;
    host_gfx_release();   /* a thread that drew (the movie's display thread) must not die owning the GL context */
    notify_threads();
    unlock_cpu();
#ifdef HOST_SDL_KERNEL
    longjmp(exit_point, 1);
#else
    pthread_exit(0);
#endif
}

#ifdef HOST_SDL_KERNEL
static int SDLCALL thread_main(void *arg)
#else
static void *thread_main(void *arg)
#endif
{
    Thr *t = arg;
#ifdef HOST_SDL_KERNEL
    void *copy = t->argp;
    if (setjmp(exit_point)) {
        SDL_free(copy);
        return 0;
    }
#endif
    lock_cpu();
    self = t;
    block(p_true, 0);
    thread_end(t->entry(t->args, t->argp));
    return 0;
}

int sceKernelCreateThread(const char *name, Entry entry, int prio, int stack, unsigned int attr, void *opt)
{
    int uid = ALLOC(K_THR, thr);
    Thr *t = &thr[uid & 0xFFF];

    t->prio = prio;
    t->entry = entry;
    t->done = 1;   /* dormant until started */
    strncpy(t->name, name ? name : "", sizeof t->name - 1);
    return uid;
}

int sceKernelStartThread(int uid, unsigned int args, void *argp)
{
    Thr *t = OBJ(uid, K_THR, thr);
#ifdef HOST_SDL_KERNEL
    SDL_Thread *worker;
#else
    pthread_attr_t a;
#endif

    if (!t)
        return ERR_UID;
    t->args = args;
    t->argp = 0;
    if (argp && args) {   /* the PSP copies the arguments to the new thread's stack */
#ifdef HOST_SDL_KERNEL
        t->argp = SDL_malloc(args);
#else
        t->argp = __libc_malloc(args);
#endif
        if (!t->argp)
            return (int)0x80020190;
        memcpy(t->argp, argp, args);
    }
    t->done = 0;
#ifdef HOST_SDL_KERNEL
    worker = SDL_CreateThread(thread_main, t->name, t);
    if (!worker) {
        SDL_free(t->argp);
        t->argp = NULL;
        t->done = 1;
        return (int)0x80020190;
    }
    SDL_DetachThread(worker);
#else
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, 1 << 20);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    pthread_create(&t->pt, &a, thread_main, t);
    pthread_attr_destroy(&a);
#endif
    preempt();
    return 0;
}

int sceKernelExitThread(int status)
{
    thread_end(status);
    return 0;
}

int sceKernelExitDeleteThread(int status)
{
    self->used = 0;
    thread_end(status);
    return 0;
}

int sceKernelDeleteThread(int uid)
{
    Thr *t = OBJ(uid, K_THR, thr);

    if (!t)
        return ERR_UID;
    if (t->done)
        t->used = 0;
    return 0;
}

static int p_end(Thr *t) { return ((Thr *)t->obj)->done; }

int sceKernelWaitThreadEnd(int uid, unsigned int *timeout)
{
    Thr *t = OBJ(uid, K_THR, thr);

    if (!t)
        return ERR_UID;
    self->obj = t;
    return block(p_end, deadline_of(timeout)) ? (int)ERR_TIMEOUT : t->status;
}

int sceKernelWaitThreadEndCB(int uid, unsigned int *timeout) { return sceKernelWaitThreadEnd(uid, timeout); }

int sceKernelGetThreadId(void) { return K_THR << 12 | (int)(self - thr); }
int sceKernelGetThreadCurrentPriority(void) { return self->prio; }

int sceKernelChangeThreadPriority(int uid, int prio)
{
    Thr *t = uid ? OBJ(uid, K_THR, thr) : self;

    if (!t)
        return ERR_UID;
    if (prio < 0 || prio > 126)   /* movie_run passes an uninitialized priority when the movie fails to open */
        return 0x80020193;
    if (prio)
        t->prio = prio;
    preempt();
    return 0;
}

static int p_wakeup(Thr *t) { return t->wakeups > 0; }

int sceKernelSleepThread(void)
{
    block(p_wakeup, 0);
    self->wakeups--;
    return 0;
}

int sceKernelSleepThreadCB(void) { return sceKernelSleepThread(); }

int sceKernelWakeupThread(int uid)
{
    Thr *t = OBJ(uid, K_THR, thr);

    if (!t)
        return ERR_UID;
    t->wakeups++;
    preempt();
    return 0;
}

int sceKernelSuspendThread(int uid)
{
    Thr *t = OBJ(uid, K_THR, thr);

    if (!t)
        return ERR_UID;
    t->suspended = 1;
    if (t == self)
        block(p_true, 0);
    return 0;
}

int sceKernelResumeThread(int uid)
{
    Thr *t = OBJ(uid, K_THR, thr);

    if (!t)
        return ERR_UID;
    t->suspended = 0;
    preempt();
    return 0;
}

int sceKernelDelayThread(unsigned int us)
{
    block(p_false, host_now_us() + (us ? us : 1));
    return 0;
}

int sceKernelDelayThreadCB(unsigned int us) { return sceKernelDelayThread(us); }
int sceKernelRotateThreadReadyQueue(int prio) { block(p_true, 0); return 0; }
int sceKernelChangeCurrentThreadAttr(unsigned int clear, unsigned int set) { return 0; }
int sceKernelCheckCallback(void) { return 0; }

int sceKernelCreateCallback(const char *name, void *fn, void *arg)
{
    static int n;

    return K_CB << 12 | ++n;
}

/* --- semaphores --- */

int sceKernelCreateSema(const char *name, unsigned int attr, int init, int max, void *opt)
{
    int uid = ALLOC(K_SEMA, sema);

    sema[uid & 0xFFF].count = init;
    sema[uid & 0xFFF].max = max;
    if (trace_sched)
        fprintf(stderr, "sema create %s uid %x idx %d init %d max %d by %s\n", name ? name : "?", uid, uid & 0xFFF, init, max, self->name);
    return uid;
}

int sceKernelDeleteSema(int uid)
{
    Sema *s = OBJ(uid, K_SEMA, sema);

    if (!s)
        return ERR_UID;
    s->used = 0;
    notify_threads();
    return 0;
}

static int p_sema(Thr *t) { return ((Sema *)t->obj)->count >= t->mode; }

int sceKernelWaitSema(int uid, int n, unsigned int *timeout)
{
    Sema *s = OBJ(uid, K_SEMA, sema);

    if (!s)
        return ERR_UID;
    if (trace_sched)
        fprintf(stderr, "sema wait idx %d n %d count %d by %s\n", (int)(uid & 0xFFF), n, s->count, self->name);
    self->obj = s;
    self->mode = n;
    if (block(p_sema, deadline_of(timeout)))
        return ERR_TIMEOUT;
    s->count -= n;
    return 0;
}

int sceKernelWaitSemaCB(int uid, int n, unsigned int *timeout) { return sceKernelWaitSema(uid, n, timeout); }

int sceKernelPollSema(int uid, int n)
{
    Sema *s = OBJ(uid, K_SEMA, sema);

    if (!s)
        return ERR_UID;
    if (s->count < n)
        return 0x800201AD;
    s->count -= n;
    return 0;
}

int sceKernelSignalSema(int uid, int n)
{
    Sema *s = OBJ(uid, K_SEMA, sema);

    if (!s)
        return ERR_UID;
    if (trace_sched)
        fprintf(stderr, "sema signal idx %d n %d count %d by %s\n", (int)(uid & 0xFFF), n, s->count, self->name);
    if (s->count + n > s->max)
        return 0x8002019D;
    s->count += n;
    preempt();
    return 0;
}

/* --- event flags --- */

int sceKernelCreateEventFlag(const char *name, int attr, int bits, void *opt)
{
    int uid = ALLOC(K_EVF, evf);

    evf[uid & 0xFFF].bits = evf[uid & 0xFFF].init = bits;
    strncpy(evf[uid & 0xFFF].name, name ? name : "", 31);
    return uid;
}

int sceKernelDeleteEventFlag(int uid)
{
    Evf *e = OBJ(uid, K_EVF, evf);

    if (!e)
        return ERR_UID;
    e->used = 0;
    return 0;
}

int sceKernelSetEventFlag(int uid, unsigned int bits)
{
    Evf *e = OBJ(uid, K_EVF, evf);

    if (!e)
        return ERR_UID;
    e->bits |= bits;
    preempt();
    return 0;
}

int sceKernelClearEventFlag(int uid, unsigned int bits)
{
    Evf *e = OBJ(uid, K_EVF, evf);

    if (!e)
        return ERR_UID;
    e->bits &= bits;   /* the PSP keeps the bits set in the argument */
    return 0;
}

static int evf_match(Evf *e, unsigned int bits, int mode)
{
    return mode & 1 ? (e->bits & bits) != 0 : (e->bits & bits) == bits;
}

static int p_evf(Thr *t) { return evf_match(t->obj, t->bits, t->mode); }

static void evf_take(Evf *e, unsigned int bits, int mode, unsigned int *out)
{
    if (out)
        *out = e->bits;
    if (mode & 0x10)
        e->bits = 0;
    else if (mode & 0x20)
        e->bits &= ~bits;
}

int sceKernelWaitEventFlag(int uid, unsigned int bits, unsigned int mode, unsigned int *out, unsigned int *timeout)
{
    Evf *e = OBJ(uid, K_EVF, evf);

    if (!e)
        return ERR_UID;
    self->obj = e;
    self->bits = bits;
    self->mode = mode;
    if (block(p_evf, deadline_of(timeout))) {
        if (out)
            *out = e->bits;
        return ERR_TIMEOUT;
    }
    evf_take(e, bits, mode, out);
    return 0;
}

int sceKernelWaitEventFlagCB(int uid, unsigned int bits, unsigned int mode, unsigned int *out, unsigned int *timeout)
{
    return sceKernelWaitEventFlag(uid, bits, mode, out, timeout);
}

int sceKernelPollEventFlag(int uid, unsigned int bits, unsigned int mode, unsigned int *out)
{
    Evf *e = OBJ(uid, K_EVF, evf);

    if (!e)
        return ERR_UID;
    if (!evf_match(e, bits, mode)) {
        if (out)
            *out = e->bits;
        return 0x800201AF;
    }
    evf_take(e, bits, mode, out);
    return 0;
}

int sceKernelReferEventFlagStatus(int uid, void *status)
{
    Evf *e = OBJ(uid, K_EVF, evf);
    unsigned int *s = status;   /* SceKernelEventFlagInfo: size, name[32], attr, init, cur, waiters */

    if (!e)
        return ERR_UID;
    memcpy(s + 1, e->name, 32);
    s[9] = 0;
    s[10] = e->init;
    s[11] = e->bits;
    s[12] = 0;
    return 0;
}

/* --- message boxes: the first word of each message is the link --- */

int sceKernelCreateMbx(const char *name, unsigned int attr, void *opt) { return ALLOC(K_MBX, mbx); }

int sceKernelDeleteMbx(int uid)
{
    Mbx *m = OBJ(uid, K_MBX, mbx);

    if (!m)
        return ERR_UID;
    m->used = 0;
    return 0;
}

int sceKernelSendMbx(int uid, void *msg)
{
    Mbx *m = OBJ(uid, K_MBX, mbx);

    if (!m)
        return ERR_UID;
    *(void **)msg = 0;
    if (m->tail)
        *m->tail = msg;
    else
        m->head = msg;
    m->tail = msg;
    preempt();
    return 0;
}

int sceKernelPollMbx(int uid, void **msg)
{
    Mbx *m = OBJ(uid, K_MBX, mbx);

    if (!m)
        return ERR_UID;
    if (!m->head)
        return ERR_NOMSG;
    *msg = m->head;
    m->head = *m->head;
    if (!m->head)
        m->tail = 0;
    return 0;
}

/* --- memory: Fpl/Vpl/partition blocks from the host heap (ponytail: no pool limits) --- */

static int blk_new(unsigned int size, void *ptr)
{
    int uid = ALLOC(K_BLK, blk);

    blk[uid & 0xFFF].size = size;
    blk[uid & 0xFFF].ptr = ptr;
    return uid;
}

static int blk_free(int uid)
{
    Block *b = OBJ(uid, K_BLK, blk);

    if (!b)
        return ERR_UID;
    block_free(b->ptr);
    b->used = 0;
    return 0;
}

int sceKernelCreateFpl(const char *name, int part, int attr, unsigned int size, unsigned int blocks, void *opt)
{
    return blk_new(size, 0);
}

int sceKernelAllocateFpl(int uid, void **data, unsigned int *timeout)
{
    Block *b = OBJ(uid, K_BLK, blk);

    if (!b)
        return ERR_UID;
    *data = block_alloc(64, b->size);
    if (!*data)
        return (int)0x80020190;
    memset(*data, 0, b->size);
    return 0;
}

int sceKernelAllocateFplCB(int uid, void **data, unsigned int *timeout) { return sceKernelAllocateFpl(uid, data, timeout); }
int sceKernelTryAllocateFpl(int uid, void **data) { return sceKernelAllocateFpl(uid, data, 0); }
int sceKernelFreeFpl(int uid, void *data) { block_free(data); return 0; }
int sceKernelDeleteFpl(int uid) { Block *b = OBJ(uid, K_BLK, blk); if (b) b->used = 0; return 0; }

int sceKernelCreateVpl(const char *name, int part, int attr, int size, void *opt) { return blk_new(size, 0); }

int sceKernelTryAllocateVpl(int uid, unsigned int size, void **data)
{
    *data = block_alloc(64, size);
    return *data ? 0 : (int)0x80020190;
}

int sceKernelAllocateVpl(int uid, unsigned int size, void **data, unsigned int *timeout)
{
    return sceKernelTryAllocateVpl(uid, size, data);
}

int sceKernelFreeVpl(int uid, void *data) { block_free(data); return 0; }
int sceKernelDeleteVpl(int uid) { Block *b = OBJ(uid, K_BLK, blk); if (b) b->used = 0; return 0; }

int sceKernelAllocPartitionMemory(int part, const char *name, int type, unsigned int size, void *addr)
{
    void *p = block_alloc(64, size);

    if (!p)
        return (int)0x80020190;
    memset(p, 0, size);
    return blk_new(size, p);
}

void *sceKernelGetBlockHeadAddr(int uid)
{
    Block *b = OBJ(uid, K_BLK, blk);

    return b ? b->ptr : 0;
}

int sceKernelFreePartitionMemory(int uid) { return blk_free(uid); }
int sceKernelMaxFreeMemSize(void) { return 24 << 20; }
int sceKernelTotalFreeMemSize(void) { return 24 << 20; }

/* --- time --- */

unsigned int sceKernelGetSystemTimeLow(void) { return (unsigned int)(host_now_us() - t0); }
long long sceKernelGetSystemTimeWide(void) { return host_now_us() - t0; }
int sceKernelLibcClock(void) { return (int)(host_now_us() - t0); }

int sceKernelLibcTime(int *t)
{
    int r = (int)time(0);

    if (t)
        *t = r;
    return r;
}

static long long wall_time_us(void)
{
#ifdef HOST_SDL_KERNEL
    SDL_Time stamp;
    return SDL_GetCurrentTime(&stamp) ? stamp / 1000 : (long long)time(NULL) * 1000000;
#else
    struct timeval tv;
    gettimeofday(&tv, 0);
    return (long long)tv.tv_sec * 1000000 + tv.tv_usec;
#endif
}

int sceKernelLibcGettimeofday(void *tp, void *tzp)
{
    long long now = wall_time_us();
    if (tp) {
        ((int *)tp)[0] = (int)(now / 1000000);
        ((int *)tp)[1] = (int)(now % 1000000);
    }
    return 0;
}

/* ScePspDateTime: year, month, day, hour, minute, second (u16), microsecond (u32). */
int sceRtcGetCurrentClockLocalTime(void *out)
{
    unsigned short *t = out;
    time_t now = time(NULL);
    struct tm *found = localtime(&now), here;       /* localtime_r is not on Windows */

    if (found == NULL)
        return -1;
    here = *found;
    t[0] = (unsigned short)(here.tm_year + 1900);
    t[1] = (unsigned short)(here.tm_mon + 1);
    t[2] = (unsigned short)here.tm_mday;
    t[3] = (unsigned short)here.tm_hour;
    t[4] = (unsigned short)here.tm_min;
    t[5] = (unsigned short)here.tm_sec;
    ((unsigned int *)out)[3] = 0;                  /* the game does not read the microseconds */
    return 0;
}

int sceRtcGetCurrentTick(unsigned long long *tick)
{
    const char *fixed = getenv("TAGFORCE_RTC");   /* the game seeds rand() with it: fixed = repeatable runs */

    if (fixed) {
        *tick = strtoull(fixed, 0, 0);
        return 0;
    }

    *tick = wall_time_us() + 62135596800000000ULL;   /* from 0001-01-01 */
    return 0;
}

/* --- display, input: 60 Hz from the host clock, buttons from the keyboard (window.c) --- */

#define VBLANK_US 16683   /* 59.94 Hz */
#define LOADING_SPEED 8

/* Test aid: run the game faster by shortening the vblank period (1 = real time). The count is anchored at the last
   change so it never jumps. */
static int vb_speed = 1;
static long long vb_n0;
static long long vb_period(void) { return VBLANK_US / vb_speed; }
static long long vb_count(long long now) { return vb_n0 + (now - vb_t0_us) / vb_period(); }

static int vb_user = 1;         /* the speed the player chose */
static int vb_loading;          /* the game is showing its loading icon (Ojama Yellow on the disc) */
static int vb_skip_loading;     /* fast loading screens, fades and script waits: off until the page turns it on */

/* Re-anchors the vblank count at the moment the effective speed changes. */
static void vb_apply(void)
{
    long long now = host_now_us();
    int speed = vb_user;

    if (vb_loading && vb_skip_loading && speed < LOADING_SPEED)
        speed = LOADING_SPEED;
    if (speed == vb_speed)
        return;
    vb_n0 = vb_count(now);
    vb_t0_us = now - (now - vb_t0_us) % vb_period();
    vb_speed = speed;
}

void host_set_speed(int speed)
{
    if (speed < 1) speed = 1;
    if (speed > 16) speed = 16;
    vb_user = speed;
    vb_apply();
}

/* The game's loading overlay (gfx_overlay_enable) turns this on and off: there is no disc to wait for here, so the
   loading screens, which count frames, run at LOADING_SPEED unless the player chose something faster. */
void host_loading(int on)
{
    vb_loading = on != 0;
    vb_apply();
}

/* Fades (src/BOOT/fade.c) last FADE_DIV times fewer frames when fast loading is on: the game counts them. */
#define FADE_DIV 4
unsigned short host_fade_frames(unsigned short frames)
{
    unsigned short f;

    if (!vb_skip_loading)
        return frames;
    f = frames / FADE_DIV;
    return f < 2 ? (frames < 2 ? frames : 2) : f;
}

/* The story scripts' "wait N frames" (op_wait, libstory): the same cut; a wait never turns into no wait. */
int host_wait_frames(int frames)
{
    if (!vb_skip_loading || frames <= 1)
        return frames;
    return frames / FADE_DIV > 0 ? frames / FADE_DIV : 1;
}

void host_set_skip_loading(int on)
{
    vb_skip_loading = on != 0;
    vb_apply();
}

int host_speed(void) { return vb_speed; }

int sceDisplayGetVcount(void) { return (int)vb_count(host_now_us()); }

int sceDisplayWaitVblankStart(void)
{
    long long n = vb_count(host_now_us()) + 1;

    block(p_false, vb_t0_us + (n - vb_n0) * vb_period());
    return 0;
}

int sceDisplayWaitVblankStartCB(void) { return sceDisplayWaitVblankStart(); }
int sceDisplayWaitVblank(void) { return sceDisplayWaitVblankStart(); }
int sceDisplayWaitVblankCB(void) { return sceDisplayWaitVblankStart(); }
float sceDisplayGetFramePerSec(void) { return 59.94005f; }

unsigned int host_pad_polls;   /* game pad reads so far (TAGFORCE_PAD counts these, window.c) */

unsigned short region_pick_value(int flag);   /* BOOT/deck.c: 0 accept, 1 cancel */

/* TAGFORCE_MOUSE=0 turns the mouse off; TAGFORCE_POINTER plays one for tests (include/host_pointer.h) */
static void pointer_setup(void)
{
    static int done;
    const char *e;

    if (done)
        return;
    done = 1;
    if ((e = getenv("TAGFORCE_MOUSE")) && !strcmp(e, "0"))
        host_pointer_enable(0);
    host_pointer_script(getenv("TAGFORCE_POINTER"));
}

/* The direction pad of a PSP cannot be pressed on two opposite sides, but keys can: while a player changes from one arrow to the other
   both are down for a moment, and the game, which looks at right and up first, would go on the wrong way. The one pressed last counts;
   the other comes back when it is released. Both at once: neither. */
static unsigned int one_way(unsigned int down)
{
    static const unsigned int sides[2] = { 0x10 | 0x40, 0x20 | 0x80 };
    static unsigned int before, older;     /* what was down in the last read; the directions that wait */
    unsigned int fresh = down & ~before;
    int i;

    for (i = 0; i < 2; i++) {
        unsigned int side = sides[i];

        if ((down & side) != side)
            older &= ~side;
        else if (fresh & side)
            older = (older & ~side) | ((fresh & side) == side ? side : side & ~fresh);
    }
    before = down;
    return down & ~older;
}

/* the main loop peeks once per pass, which is a frame of the mouse; the movie player has its own blocking reads */
static void pad_fill(unsigned int *pad, int count, int movie)
{
    unsigned int b = one_way(host_buttons()), ms = (unsigned int)(host_now_us() / 1000);
    int i;

    pointer_setup();
    if (movie)
        b |= host_pointer_movie_frame(region_pick_value(0), ms);
    else
        b |= host_pointer_begin_frame(b, region_pick_value(1), ms);

    host_pad_polls++;
    if (trace_pad && host_pad_polls % 100 == 0) {
        extern unsigned int frame_no;   /* ge.c */
        fprintf(stderr, "pad: poll %u at %lld ms, frame %u\n", host_pad_polls, (host_now_us() - t0) / 1000, frame_no);
    }
    for (i = 0; i < count; i++, pad += 4) {   /* SceCtrlData: time, buttons, lx, ly, reserved[6] */
        pad[0] = sceKernelGetSystemTimeLow();
        pad[1] = b;
        pad[2] = 0x8080;
        pad[3] = 0;
    }
}

int sceCtrlPeekBufferPositive(void *pad, int count)
{
    pad_fill(pad, count, 0);
    return count;
}

int sceCtrlReadBufferPositive(void *pad, int count)
{
    sceDisplayWaitVblankStart();   /* the PSP blocks until the next sample (one per vblank) */
    pad_fill(pad, count, 1);
    return count;
}

/* --- vblank sub-interrupt handlers (intno 30): a prio-0 kernel thread calls them every vblank. The movie player's
   ctrl_vblank_handler sets the event flag its display and main loops wait on; nobody else registers one --- */

typedef struct { int (*fn)(int, void *); void *arg; int on; } SubIntr;
static SubIntr vblank_sub[16];
static int vblank_thr;

static int vblank_thread(unsigned int args, void *argp)
{
    int i;

    for (;;) {
        sceDisplayWaitVblankStart();
        for (i = 0; i < 16; i++)
            if (vblank_sub[i].fn && vblank_sub[i].on)
                vblank_sub[i].fn(i, vblank_sub[i].arg);
    }
    return 0;
}

int sceKernelRegisterSubIntrHandler(int intno, int no, void *handler, void *arg)
{
    if (intno != 30 || no < 0 || no >= 16)
        return 0x80020065;   /* ERROR_KERNEL_NOT_FOUND_INTERRUPT */
    vblank_sub[no].fn = handler;
    vblank_sub[no].arg = arg;
    vblank_sub[no].on = 0;
    if (!vblank_thr) {
        vblank_thr = sceKernelCreateThread("vblank_intr", vblank_thread, 0, 0x1000, 0, 0);
        sceKernelStartThread(vblank_thr, 0, 0);
    }
    return 0;
}

int sceKernelReleaseSubIntrHandler(int intno, int no)
{
    if (intno != 30 || no < 0 || no >= 16)
        return 0x80020065;
    vblank_sub[no].fn = 0;
    return 0;
}

int sceKernelEnableSubIntr(int intno, int no)
{
    if (intno != 30 || no < 0 || no >= 16)
        return 0x80020065;
    vblank_sub[no].on = 1;
    return 0;
}

int sceKernelDisableSubIntr(int intno, int no)
{
    if (intno != 30 || no < 0 || no >= 16)
        return 0x80020065;
    vblank_sub[no].on = 0;
    return 0;
}

/* --- audio output (audio.c): the device write happens off the CPU, as a wait --- */

/* sleeps until `deadline` (host_now_us), as a blocking call: the no-device pacing of the sound thread */
void host_sleep_until(long long deadline) { block(p_false, deadline); }

/* leave the CPU for a blocking host call (ALSA write) and take it back: like any wait, the thread returns only
   when it is the highest-priority ready one (the sound thread is, so it preempts at the next scheduling point) */
void host_cpu_leave(void)
{
    self->pred = p_false;
    self->deadline = 0;
    host_gfx_release();
    notify_threads();
    unlock_cpu();
}

void host_cpu_enter(void)
{
    lock_cpu();
    block(p_true, 0);
}

#ifndef HOST_SDL_KERNEL
/* --- SIGUSR1: every game thread's state on stderr (the "frames stop" hang of step 5a; `kill -USR1 <pid>`) --- */

static void dump_threads(int sig)
{
    long long now = host_now_us() - t0;
    char line[256];
    int i, n;

    for (i = 1; i < NTHR; i++) {
        Thr *t = &thr[i];
        const char *w = "ready";
        int idx = t->obj ? (int)(((char *)t->obj - (char *)sema) / sizeof(Sema)) : 0;

        if (!t->used)
            continue;
        if (t->done)
            w = "done";
        else if (t->pred == p_end)
            w = "thread end";
        else if (t->pred == p_wakeup)
            w = "sleep";
        else if (t->pred == p_sema)
            w = "sema";
        else if (t->pred == p_evf)
            w = "evf";
        else if (t->pred == p_false)
            w = "delay/host";
        else if (t->pred == p_true)
            w = "yield";
        n = snprintf(line, sizeof line, "thread %-16s prio %3d %-10s obj %d bits %x mode %x deadline %+lld ms%s\n",
                     t->name, t->prio, w, t->pred == p_sema ? idx : t->pred == p_evf ? (int)(((Evf *)t->obj) - evf) : 0,
                     t->bits, t->mode, t->deadline ? (t->deadline - t0 - now) / 1000 : 0, t->suspended ? " suspended" : "");
        write(2, line, n);
    }
    n = snprintf(line, sizeof line, "t = %lld ms, vblank %d, pad polls %u\n", now / 1000, sceDisplayGetVcount(), host_pad_polls);
    write(2, line, n);
}

__attribute__((constructor)) static void dump_init(void) { signal(SIGUSR1, dump_threads); }
#ifdef __EMSCRIPTEN__
/* wasm has no kill(1): the page or the node runner calls this (TAGFORCE_DUMP_EVERY=<ms> in platform/web/pre.js) */
__attribute__((used)) void host_dump_threads(void) { dump_threads(0); }
#endif

#endif

/* --- exit --- */

int sceKernelExitGame(void)
{
    host_audio_finish_capture();
    fprintf(stderr, "sceKernelExitGame\n");
    _Exit(0);
}

/* Test aid: show whole dialogs at once. The game's own "text speed" option has an instant setting (2); this forces it
   (env TAGFORCE_TEXT_INSTANT=1, or host_set_text_instant from the browser page). */
static volatile int text_instant = -1;

int host_text_instant(void)
{
    if (text_instant < 0)
        text_instant = getenv("TAGFORCE_TEXT_INSTANT") != 0;
    return text_instant;
}

void host_set_text_instant(int on) { text_instant = on != 0; }
