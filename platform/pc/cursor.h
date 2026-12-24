/* Images of the mouse pointer for the native hosts (docs/features/F335/FEATURE.md, section 4.7): a bundled set of
   platform/web/ui/cursors/ or a PNG of the player. Host code only; the page has its own (platform/web/ui/lib/cursor.js). */
#ifndef HOST_CURSOR_H
#define HOST_CURSOR_H

#define HOST_CURSOR_STATES 5           /* HOST_HINT_NORMAL to HOST_HINT_DRAGGING, by number */

typedef struct HostCursor {
    int size;                          /* each image is size x size pixels, 4 bytes R G B A, alpha not multiplied; 0 = empty */
    int hot_x, hot_y;                  /* the pixel that points */
    unsigned char *image[HOST_CURSOR_STATES];
} HostCursor;

/* spec: the name of a bundled set or the path of a PNG. size: 16 to 128. 1, or 0 with `out` empty and the reason on stderr
   (POINTER_IMAGE). The point of a PNG is its top left corner. Free with host_cursor_free. */
int host_cursor_load(const char *spec, int size, HostCursor *out);
/* The same with TAGFORCE_CURSOR (default: classic), TAGFORCE_CURSOR_SIZE (default 32) and, for a PNG, TAGFORCE_CURSOR_HOT="x,y" in its
   pixels. */
int host_cursor_chosen(HostCursor *out);
/* Safe on an empty one. */
void host_cursor_free(HostCursor *cursor);

#endif
