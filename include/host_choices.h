#ifndef TFGX_HOST_CHOICES_H
#define TFGX_HOST_CHOICES_H
/* One window with every choice in it, as the game has for its own cards with "select 1 of these effects": what cannot be used now is grey.
   The game's list has room for the number of one of its texts; from HOST_MENU_TEXT on it is one of host_menu_text (platform/pc/cards.c). */
#define HOST_MENU_MAX 8
#define HOST_MENU_TEXT 0x1F00                  /* the numbers have 13 bits, and the game's texts stop far below */
#define HOST_MENU_LETTERS 160
#define HOST_MENU_WIDTH 300                    /* of the tabs together: the texts of the player's cards are longer than the game's */
extern unsigned short host_menu_text[HOST_MENU_MAX][HOST_MENU_LETTERS];
#endif
