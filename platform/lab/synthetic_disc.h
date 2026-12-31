/* A card database without a disc: one monster without rules of its own and the Tokens of the game that the cards of the player can name. */
#define OLD 4700
static CardProp prop[2480];
static CardIndex index_[2481];
static unsigned int password[2480], dialogs[0x1000];
static unsigned short sort[2480], genre[2480 * 3], int_id[2958], top[2], blank[2], first_name[] = u"Thestalos the Firestorm Monarch";

static void disc(void)
{
    int i;

    for (i = 0; i < 2958; i++) int_id[i] = 0;
    int_id[OLD - 4000] = 2479;                                      /* the last row, so that the tables have their size */
    prop[2479].unk0 = OLD; prop[2479].atk = 120; prop[2479].def = 80; prop[2479].in_game = 1;
    prop[2479].kind = 1; prop[2479].level = 4; prop[2479].type = 1;
#ifdef SUBSTITUTE                                                  /* another plain monster, and one of those that stand for a Fusion Material */
    int_id[OLD + 1 - 4000] = 2450; prop[2450] = prop[2479]; prop[2450].unk0 = OLD + 1;
    int_id[SUBSTITUTE - 4000] = 2449; prop[2449] = prop[2479]; prop[2449].unk0 = SUBSTITUTE;
    int_id[0x1119 - 4000] = 2448; prop[2448] = prop[2479]; prop[2448].unk0 = 0x1119; prop[2448].atk = 260; prop[2448].def = 220; prop[2448].level = 7; prop[2448].attribute = 1;      /* Sanga of the Thunder */
    int_id[0x166C - 4000] = 2447; prop[2447] = prop[2479]; prop[2447].unk0 = 0x166C; prop[2447].atk = prop[2447].def = 0; prop[2447].kind = 9; prop[2447].type = 0x17; prop[2447].prop5_hi = 1;      /* Skill Drain */
    int_id[0x13A7 - 4000] = 2445; prop[2445] = prop[2479]; prop[2445].unk0 = 0x13A7; prop[2445].atk = 40; prop[2445].def = 150; prop[2445].level = 3; prop[2445].attribute = 1;      /* Injection Fairy Lily */
    int_id[0xFF0 - 4000] = 2444; prop[2444] = prop[2479]; prop[2444].unk0 = 0xFF0; prop[2444].atk = 170; prop[2444].def = 100; prop[2444].level = 4;      /* a usual attacker, for include/host_think.h */
    int_id[0x1956 - 4000] = 2446; prop[2446] = prop[2479]; prop[2446].unk0 = 0x1956; prop[2446].atk = 200; prop[2446].def = 250; prop[2446].level = 6; prop[2446].attribute = 3;      /* Elemental Hero Rampart Blaster */
    for (i = 0; i < 3; i++) {                                       /* X-Head Cannon, Z-Metal Tank and XZ-Tank Cannon, which no Fusion Spell of the game brings */
        static const unsigned short xz[3] = { 0x1580, 0x15B3, 0x15F9 };

        int_id[xz[i] - 4000] = 2443 - i; prop[2443 - i] = prop[2479]; prop[2443 - i].unk0 = xz[i];
    }
    prop[2441].attribute = 3; prop[2441].level = 8; prop[2441].atk = 240;
#endif
    int_id[0x14F9 - 4000] = 2478;                                   /* the Token */
    prop[2478].unk0 = 0x14F9; prop[2478].in_game = 1; prop[2478].kind = 3; prop[2478].level = 1; prop[2478].type = 2; prop[2478].attribute = 9;
    int_id[0x154F - 4000] = 2477; int_id[0x1550 - 4000] = 2476; int_id[0x1551 - 4000] = 2475;
    for (i = 2475; i < 2478; i++) { prop[i] = prop[2478]; prop[i].atk = 5; prop[i].def = 6; prop[i].unk0 = i == 2477 ? 0x154F : i == 2476 ? 0x1550 : 0x1551; }
    card_db_ptr->prop = prop; card_db_ptr->index = index_; card_db_ptr->password = password; card_db_ptr->sort = sort;
    card_db_ptr->genre = genre; card_db_ptr->int_id = int_id; card_db_ptr->top = top;
    card_db_ptr->name = card_db_ptr->desc = card_db_ptr->dlg_text = (unsigned char *)blank;
    card_db_ptr->name = (unsigned char *)first_name;                /* row 0 has it too, but no card has row 0 */
    card_db_ptr->dlg_index = dialogs;
    host_cards_install(card_db_ptr);
}
