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
void host_recipe_tell(int type, int part, int month, int day, int deck);      /* to the console, when a duel of the story begins */
/* What the lists need to know: the recipes that are there from the start are unlocked. Call it before a list is made. */
void host_recipes_unlock(void);
/* The duel of the setup (GameState) was won: the recipes of the opponents are unlocked. */
void host_recipes_beaten(void *setup);
void host_recipes_changed(void);               /* the file is another one: it is read again at the next question */

#endif
