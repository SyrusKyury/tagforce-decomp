/* The file of a save with the records of the player's cards after what the game writes (platform/pc/utility.c). argv[1]: an empty folder. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../platform/pc/utility.c"

static const char *folder;
static int tail, given = -1;
static unsigned char seen[HOST_INV_BYTES];

int host_save_dir(char *out, int capacity) { return snprintf(out, capacity, "%s", folder) < capacity; }
int host_cache_dir(char *out, int capacity) { return host_save_dir(out, capacity); }
void host_make_parents(char *path) { char order[700]; snprintf(order, sizeof order, "mkdir -p \"$(dirname '%s')\"", path); if (system(order) != 0) exit(3); }
int host_text_start(const char *init, int max) { (void)init; (void)max; exit(5); }
int host_text_poll(char *out, int n) { (void)out; (void)n; exit(5); }
int host_inv_write(unsigned char *out, int room) { if (tail > room) exit(4); memset(out, 0x5A, tail); return tail; }
void host_inv_read(const unsigned char *from, int size) { given = size; memcpy(seen, from, size); }

#define CHECK(x) do { if (!(x)) { printf("FAIL %d: %s\n", __LINE__, #x); return 1; } } while (0)
int main(int argc, char **argv)
{
    static unsigned char body[0x10000], back[0x10000 + 64];
    static SaveParam p;
    char path[640];
    int i;

    if (argc < 2)
        return 2;
    folder = argv[1];
    for (i = 0; i < 0x10000; i++)
        body[i] = (unsigned char)(i * 7);
    strcpy(p.game_name, "ULUS10136"); strcpy(p.save_name, "T"); strcpy(p.file_name, "DATA.BIN");
    p.data_size = p.data_buf_size = 0x10000;
    for (i = 0; i < 3; i++) {                      /* without records the file is that of the game; then with them; then again without */
        tail = i == 1 ? 5936 : 0;
        p.data_buf = body;
        CHECK(sd_save(&p) == 0);
        CHECK(sd_path(&p, p.file_name, path, sizeof path) && file_size(path) == 0x10000 + tail);
        memset(back, 0, sizeof back);
        p.data_buf = back; given = -1;
        CHECK(sd_load(&p) == 0);
        CHECK(p.data_size == 0x10000 && memcmp(back, body, 0x10000) == 0 && back[0x10000] == 0);
        CHECK(given == tail && (tail == 0 || (seen[0] == 0x5A && seen[tail - 1] == 0x5A)));
    }
    puts("ok");
    return 0;
}
