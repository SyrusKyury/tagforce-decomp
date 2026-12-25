/* Surrender in the menu of the player's deck: possible in every turn, after the question. The game itself refuses before the tenth. */
#include "check.h"
#include "duel.h"

void duel_088349BC(void);
extern unsigned int duel_turn;
extern int duel_w_08919624, duel_w_08919638, duel_w_08919644;
extern unsigned int duel_w_0891964C;

static int asked, refused, command[2], commands;

int duel_0884AD18(int text) { asked = text; return 0; }
void duel_0884ACD8(unsigned int p, int text) { (void)p; (void)text; refused++; }
void duel_cmd(unsigned short a, unsigned short b, unsigned short c, unsigned short d)
{
    (void)c;
    (void)d;
    command[0] = a;
    command[1] = b;
    commands++;
}

void suite(void)
{
    int turn, side, yes;

    test_case("surrender in every turn");
    for (turn = 0; turn < 12; turn++) {
        for (side = 0; side < 2; side++) {
            for (yes = 0; yes < 2; yes++) {
                asked = refused = commands = 0;
                duel_turn = turn;
                duel_w_0891964C = side;
                duel_w_08919638 = 1;
                duel_w_08919644 = 0;
                duel_088349BC();
                CHECK(asked == 6 && refused == 0 && commands == 0 && duel_w_08919638 == 1);
                duel_w_08919624 = yes;                    /* the answer */
                duel_088349BC();
                CHECK(commands == yes && duel_w_08919638 == 0);
                CHECK(!yes || (command[0] == (0x23 | (side ? 0x8000 : 0)) && command[1] == 10));
            }
        }
    }
}
