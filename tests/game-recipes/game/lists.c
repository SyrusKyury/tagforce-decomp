/* What the list of decks of Free Duel shows; a file of its own, because the headers of the modules do not go together. */
#include "libtitle.h"
int list_of(int type);
int listed(int id);
void tdl_decks_build(int type);
int list_of(int type) { title.duel.tail.ext.nrecipe = 0; tdl_decks_build(type); return title.duel.tail.ext.nrecipe; }
int listed(int id) { int i; for (i = 0; i < title.duel.tail.ext.nrecipe; i++) if (title.duel.tail.ext.recipe[i].id == id) return 1; return 0; }
