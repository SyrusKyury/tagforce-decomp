/* Pictures of the author at a higher resolution than the game has (platform/pc/sharp.c). The game keeps its small picture, whose size and place its code knows; where that one is drawn
   (platform/pc/ge.c) a larger one takes its place, with the same coordinates. Only for the port: the names are weak, so that code without sharp.c works with the small ones alone. */
#ifndef HOST_SHARP_H
#define HOST_SHARP_H
#define HOST_SHARP_MAX 4               /* so many times as large at most, in each direction */
#ifndef HOST_SHARP_WEAK                /* sharp.c itself defines it as nothing */
#define HOST_SHARP_WEAK __attribute__((weak))
#endif

/* The small picture at `small` (the first dot, w x h of a texture of 8888) is a part of a picture of looks.bin from now on: its dots from (0, 0), as many as fit into part_w x part_h small ones.
   kind, number, face: as in include/host_looks.h. Without a large one there the small one is forgotten. Cheap when nothing changes: it can be said in each frame. */
HOST_SHARP_WEAK void host_sharp_look(const void *small, int w, int h, int part_w, int part_h, int kind, int number, int face);
/* The same with dots that the caller has made and keeps: part_w * times of them in a line, `line` from one line to the next. What they show has changed when this is called. */
HOST_SHARP_WEAK void host_sharp_dots(const void *small, int w, int h, int part_w, int part_h, int times, const unsigned int *dots, int line);
HOST_SHARP_WEAK void host_sharp_forget(const void *small);
/* The dots of a picture of looks.bin, which the caller gives back, and its size and how many times as large it is; 0: there is none. */
HOST_SHARP_WEAK unsigned int *host_sharp_read(int kind, int number, int face, int *w, int *h, int *times);

HOST_SHARP_WEAK void *host_sharp_room(int bytes);
HOST_SHARP_WEAK void host_sharp_give(void *room);

/* ge.c: the texture in place of the w x h one at small, 0 for none. put(id or 0, dots, line, w, h, whole w, whole h) makes one; with dots 0 it takes it away. */
typedef unsigned HostSharpPut(unsigned id, const unsigned int *dots, int line, int w, int h, int all_w, int all_h);
unsigned host_sharp_texture(const void *small, int w, int h, unsigned frame, HostSharpPut *put);
#endif
