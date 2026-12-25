/* Where the parts of an EHF animation are, for the port only (docs/features/F335/FEATURE.md, sections 4.3 and 6.1).

   Game sources include this file inside #ifndef __MWERKS__. It needs no other header. */
#ifndef HOST_EHF_H
#define HOST_EHF_H

/* The rectangle x, y, w, h, in game pixels, of what the animation shows at `frame` and not, or differently, at `base`; for example a lit
   button against the same button at rest. base -1: everything it shows. Invisible parts and masks do not count.
   ehf: a file or an instance, as for ehf_draw. The offset of ehf_set_pos is included, the ones of the draw options are not.
   0, and box is not written, when a frame does not exist, nothing differs, or there are more than 512 parts.
   The animation goes on where it was. Slow (it plays the timeline from its start): call it once and keep the result. Game thread. */
int ehf_frame_box(void *ehf, int frame, int base, int box[4]);

/* The same for what the animation shows at `frame` and at none of the n frames of `bases`. For one of several buttons: with its frame at
   rest and the frames of other lit buttons, a part that moves or blinks on its own at the same time does not count. */
int ehf_frame_own_box(void *ehf, int frame, const int *bases, int n, int box[4]);

#endif
