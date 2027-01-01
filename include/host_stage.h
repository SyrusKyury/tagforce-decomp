/* The scenes of the player's events move people on the map: a character comes to a cell, walks to another one, turns and goes away. Only for the port.
   libstory asks (src/libstory/s_fldset.c, host_stage_op) with a field command of its own, libfield does it (include/host_stage_field.h). */
#ifndef HOST_STAGE_H
#define HOST_STAGE_H

#define HOST_STAGE_COMMAND 0x40        /* of fld_cmd_start: after those of the game, 0 to 0x20 */
#define HOST_STAGE_PLAYER 1            /* `who` for the player, as FieldChr.kind; the others have the number of the save, 2 to 151 */

enum { HOST_STAGE_LOOK /* there -> 1 he is on the map, 0 there is room for him, -1 there is none. Before he is loaded with the command 8 */,
       HOST_STAGE_LOADED /* after that: he belongs to the scene and goes with it */,
       HOST_STAGE_PLACE, HOST_STAGE_WALK, HOST_STAGE_TURN, HOST_STAGE_LEAVE /* who 0: all that belong to the scene */, HOST_STAGE_WAIT /* until who, 0 all, has arrived */,
       HOST_STAGE_PICTURE /* the picture who - 1 of the author over the screen, 0: none (src/libfield/f_pict.c) */ };

typedef struct HostStage {
    int what, who;
    int x, z;                          /* cell */
    int dir;                           /* 0 to 7, -1 as he is; TURN: 8 towards the character `x` */
    int run;
    int there;
} HostStage;

void host_stage_reset(void);           /* the people of the map are gone */
int host_stage_start(HostStage *s);
int host_stage_done(HostStage *s);
void host_stage_update(void);          /* each frame, before the people of the map */
int host_stage_player_walks(void);
#endif
