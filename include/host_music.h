/* Music of the author in the scenes of his events (platform/pc/music.c). Only for the port. */
#ifndef HOST_MUSIC_H
#define HOST_MUSIC_H
int host_music_play(int number);       /* again and again, until host_music_stop; what plays already goes on. 0: it is not there */
void host_music_stop(void);            /* fades out, and waits for it */

/* One block: both channels begin with where they are (s16) and their step (u8), then a byte for each sample, left in its lower half. IMA ADPCM. out: left, right, left... */
#define MUSIC_BLOCK 1024
#define MUSIC_BLOCK_BYTES (8 + MUSIC_BLOCK)
void host_music_decode(const unsigned char *block, short *out);
#endif
