/* Pictures of the author over the whole screen in the scenes of his events (platform/pc/pictures.c). Only for the port. */
#ifndef HOST_PICTURES_H
#define HOST_PICTURES_H
#define HOST_PICTURES_MAX 60
#define HOST_PICTURE_W 480
#define HOST_PICTURE_H 272
void *host_picture(int number);        /* a GIM of 512x512 with the picture at its left top; the next call writes over it. 0: it is not there */
#endif
