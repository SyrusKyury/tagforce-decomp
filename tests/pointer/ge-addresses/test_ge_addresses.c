/* Vertices, indices and jumps of a display list anywhere in the memory of the host: what src/BOOT/dl.c writes, read as platform/pc/ge.c
   reads it. An animation (EHF) has its vertices in its pack, and packs can lie above 256 MB in the page. */
#include "check.h"
#include "video/ge_addr.h"

unsigned int *dl_draw_array(unsigned int *list, int prim, unsigned int vtype, int count, void *indices, void *vertices);
unsigned int *dl_draw_array_n(unsigned int *list, int prim, unsigned int vtype, int count, int times, void *indices, void *vertices);
unsigned int *dl_alloc_inline(unsigned int **list, int bytes);

/* the address that the last command `op` of the list means */
static unsigned int address(const unsigned int *p, const unsigned int *end, unsigned int op)
{
    unsigned int base = 0, a = 0;

    for (; p < end; p++) {
        if (*p >> 24 == 0x10)
            base = *p & 0xFFFFFF;
        else if (*p >> 24 == op)
            a = ge_complete(ge_address(base, *p & 0xFFFFFF, 0), (unsigned int)p);
    }
    return a;
}

void suite(void)
{
    static const unsigned int places[] = { 0x08804000, 0x0FFFFFF0, 0x10000000, 0x12345670, 0x1BCDEF00, 0x28000040, 0x47FFFFC0, 0xBFFF0000 };
    static unsigned int list[64];
    unsigned int *end;
    int i;

    for (i = 0; i < (int)(sizeof(places) / sizeof(places[0])); i++) {
        void *vertices = (void *)places[i], *indices = (void *)(places[i] ^ 0x01000100);

        test_case("vertices and indices");
        end = dl_draw_array(list, 3, 0x1000, 6, indices, vertices);
        EQUAL(address(list, end, 0x01), places[i]);
        EQUAL(address(list, end, 0x02), places[i] ^ 0x01000100);
        end = dl_draw_array_n(list, 3, 0, 6, 2, 0, vertices);
        EQUAL(address(list, end, 0x01), places[i]);
    }
    test_case("room inside the list");
    end = list;
    dl_alloc_inline(&end, 40);
    EQUAL(address(list, list + 2, 0x08), (unsigned int)end);
    test_case("a list with 4 high bits is completed from its own place");
    EQUAL(ge_complete(ge_address(0x050000, 0x123450, 0), 0xF5000000), 0xF5123450);
    EQUAL(ge_complete(ge_address(0x050000, 0x123450, 0), 0xF6000000), 0x05123450);
    EQUAL(ge_complete(0x18000000, 0x28000000), 0x18000000);
    test_case("relative to a register");
    EQUAL(ge_address(0, 0x40, 0x12345600), 0x12345640);
}
