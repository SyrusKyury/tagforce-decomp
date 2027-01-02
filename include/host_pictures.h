/* Pictures of the author over the whole screen in the scenes of his events (platform/pc/pictures.c). Only for the port. */
#ifndef HOST_PICTURES_H
#define HOST_PICTURES_H
#define HOST_PICTURES_MAX 60
#define HOST_PICTURE_W 480
#define HOST_PICTURE_H 272
void *host_picture(int number);        /* a GIM of 512x512 with the picture at its left top; the next call writes over it. 0: it is not there */
void host_gim_head(unsigned char *gim, int side);    /* the first 0x80 bytes of a GIM of side x side dots of 8888, its lines one after the other */
#endif
