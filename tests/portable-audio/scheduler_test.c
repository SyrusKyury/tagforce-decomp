#include <stddef.h>
#include <stdint.h>
#undef NDEBUG
#include <assert.h>

int crt0_thread_prio = 20;
unsigned int frame_no;
void host_gfx_release(void) {}
void host_audio_finish_capture(void) {}
unsigned int host_buttons(void) { return 0; }
/* The mouse (include/host_pointer.h) and the region: the pad is not read here. */
void host_pointer_enable(int on) { (void)on; }
void host_pointer_script(const char *text) { (void)text; }
unsigned int host_pointer_begin_frame(unsigned int pad, unsigned int cancel, unsigned int ms) { (void)pad; (void)cancel; (void)ms; return 0; }
unsigned int host_pointer_movie_frame(unsigned int accept, unsigned int ms) { (void)accept; (void)ms; return 0; }
unsigned short region_pick_value(int flag) { (void)flag; return 0; }

int host_scheduler_run(void (*entry)(void));
int sceKernelCreateThread(const char *, int (*)(unsigned int, void *), int, int, unsigned int, void *);
int sceKernelStartThread(int, unsigned int, void *);
int sceKernelWaitThreadEnd(int, unsigned int *);
int sceKernelExitThread(int);
int sceKernelDeleteThread(int);
int sceKernelCreateSema(const char *, unsigned int, int, int, void *);
int sceKernelWaitSema(int, int, unsigned int *);
int sceKernelSignalSema(int, int);
int sceKernelDeleteSema(int);
int sceKernelDelayThread(unsigned int);
long long host_now_us(void);
int sceRtcGetCurrentTick(unsigned long long *);
int sceRtcGetCurrentClockLocalTime(void *);
int sceKernelAllocPartitionMemory(int, const char *, int, unsigned int, void *);
void *sceKernelGetBlockHeadAddr(int);
int sceKernelFreePartitionMemory(int);

static int gate, stage;
static int child(unsigned int length, void *copy)
{
    assert(length == sizeof(int) && *(int *)copy == 42);
    *(int *)copy = 0;
    stage = 1;
    assert(!sceKernelWaitSema(gate, 1, NULL));
    stage = 2;
    sceKernelExitThread(17);
    return 99;
}

static void exercise(void)
{
    unsigned long long tick;
    unsigned int timeout = 1000;
    int original = 42;
    int id, block;
    long long before = host_now_us();
    assert(!sceKernelDelayThread(1500));
    assert(host_now_us() - before >= 1500);
    assert(!sceRtcGetCurrentTick(&tick) && tick == 1234567);
    {
        unsigned short now[8] = { 0 };                                    /* ScePspDateTime: a recipe is saved with it */
        assert(!sceRtcGetCurrentClockLocalTime(now) && now[0] >= 2026 && now[1] >= 1 && now[1] <= 12 && now[2] >= 1 && now[2] <= 31 && now[3] < 24 && now[4] < 60);
    }
    gate = sceKernelCreateSema("gate", 0, 0, 1, NULL);
    assert(sceKernelWaitSema(gate, 1, &timeout) < 0);
    id = sceKernelCreateThread("preempt", child, 10, 0, 0, NULL);
    assert(!sceKernelStartThread(id, sizeof original, &original));
    assert(stage == 1 && original == 42);
    assert(!sceKernelSignalSema(gate, 1));
    assert(stage == 2);
    assert(sceKernelWaitThreadEnd(id, NULL) == 17);
    assert(!sceKernelDeleteThread(id));
    assert(!sceKernelDeleteSema(gate));
    block = sceKernelAllocPartitionMemory(0, "aligned", 0, 127, NULL);
    assert(sceKernelGetBlockHeadAddr(block));
    assert(((uintptr_t)sceKernelGetBlockHeadAddr(block) & 63) == 0);
    assert(!sceKernelFreePartitionMemory(block));
}

int main(void)
{
    return host_scheduler_run(exercise);
}
