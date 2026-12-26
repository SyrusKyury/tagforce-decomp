/* Recipes made by the player (platform/pc/recipes.c): a deck that a character plays in a part of the story. Only for the port. */
#ifndef HOST_RECIPES_H
#define HOST_RECIPES_H

/* The numbers after those of the game (1..0x15E) and the special ones (0x15F..0x162), as far as the save remembers what is unlocked (deck_names[384]). */
#define HOST_RECIPE_FIRST 0x163
#define HOST_RECIPE_END 0x180
#define HOST_RECIPES_MAX (HOST_RECIPE_END - HOST_RECIPE_FIRST)

int host_recipe_there(int id);                 /* it is one of these, on, and its deck can be played with the cards that are there now */
unsigned short *host_recipe_name(int id);      /* UTF-16; 0 without one */
void host_recipe_deck(int id, void *out);      /* RecipeData; all 0 without one */
int host_recipe_of(int id);                    /* the character (PlayerSlot.type), 0 without one */
int host_recipe_open(int id);                  /* in the list from the start */
/* The recipe character `type` plays today, 0 none: the one that was added last. part: 1 to 3; month 1 (May) to 8 (December). */
int host_recipe_today(int type, int part, int month, int day);
/* What the lists need to know: the recipes that are there from the start are unlocked. Call it before a list is made. */
void host_recipes_unlock(void);
/* The duel of the setup (GameState) was won: the recipes of the opponents are unlocked. */
void host_recipes_beaten(void *setup);
void host_recipes_changed(void);               /* the file is another one: it is read again at the next question */

/* The decks of the player, for the page that makes recipes of them: 0 the one in use, 1.. the saved ones. which: 0 main, 1 extra, 2 side, as in RecipeData. */
#define HOST_DECKS 49
unsigned short *host_deck_name(int i);         /* 0: there is no such deck */
int host_deck_count(int i, int which);
int host_deck_card(int i, int which, int n);   /* a number of the game, or 0x8000 + the slot of a card of the player; 0 none */
unsigned short *host_character_name(int type); /* 0 for a number without a character */

#endif
