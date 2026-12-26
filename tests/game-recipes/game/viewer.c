/* What the recipe viewer shows. */
#include "librecipe_viewer.h"
int viewed(int id);
int viewed(int id) { int i; for (i = 0; i < rv.n_recipes; i++) if (rv.recipes[i].index == id) return 1; return 0; }
