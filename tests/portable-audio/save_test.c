#include "../../include/savedata.h"
#include <string.h>
#undef NDEBUG
#include <assert.h>

int host_text_start(const char *init, int limit) { return 0; }
int host_text_poll(char *out, int size) { return 0; }
int sceUtilitySavedataInitStart(SaveParam *p);

/* the records of the player's cards (src/BOOT/inv.c) */
static int tail, given;
static unsigned char seen;
int host_inv_write(unsigned char *out, int room) { assert(tail <= room); memset(out, 0x5A, tail); return tail; }
void host_inv_read(const unsigned char *from, int size) { given = size; seen = size > 0 ? from[size - 1] : 0; }

static int perform(SaveParam *p, int mode)
{
    p->mode = mode;
    assert(sceUtilitySavedataInitStart(p) == 0);
    return p->base[7];
}

int main(void)
{
    SaveParam p = {0};
    unsigned char data[] = {0, 10, 13, 255};
    strcpy(p.game_name, "TEST");
    strcpy(p.save_name, "01");
    strcpy(p.file_name, "slot.bin");
    p.data_buf = data;
    p.data_buf_size = p.data_size = sizeof data;
    assert(!perform(&p, 1));
    data[0] = 45;
    assert(!perform(&p, 3));
    p.data_size++;
    data[0] = 99;
    assert(perform(&p, 3) < 0);
    p.data_buf_size = 1;
    assert(perform(&p, 2) < 0 && data[0] == 99);
    p.data_buf_size = sizeof data;
    memset(data, 0, sizeof data);
    assert(!perform(&p, 0));
    assert(p.data_size == 4 && !memcmp(data, "\055\012\015\377", 4));
    strcpy(p.file_name, "../escape");
    assert(perform(&p, 3) < 0);
    strcpy(p.file_name, "slot.bin");
    assert(!perform(&p, 7));
    assert(perform(&p, 2) < 0);

    static unsigned char whole[0x10000];
    p.data_buf = whole;
    p.data_buf_size = p.data_size = sizeof whole;
    for (int i = 0; i < 3; i++) {                  /* without records, with them after the bytes of the game, without again */
        tail = i == 1 ? 5936 : 0;
        memset(whole, i + 1, sizeof whole);
        assert(!perform(&p, 3));
        memset(whole, 0, sizeof whole);
        given = -1;
        assert(!perform(&p, 2));
        assert(p.data_size == sizeof whole && whole[0] == i + 1 && whole[0xFFFF] == i + 1 && given == tail && seen == (tail ? 0x5A : 0));
    }
    assert(!perform(&p, 7));
    return 0;
}
