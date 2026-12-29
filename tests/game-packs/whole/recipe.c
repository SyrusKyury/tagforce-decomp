/* A recipe on the screen of src/librecipe_viewer: four times `id` and twice 4017. What it shows of the cards `which`: owned or not, the last first. */
#include "librecipe_viewer.h"
#include "game.h"

void rv_fill_grid(RvCards *c, RecipeData *src);
void *rvres_get(unsigned short id) { static unsigned short files[] = { 2, 4007, 4017 }; (void)id; return files; }
void qsort(void *base, unsigned int n, unsigned int size, int (*cmp)(const void *, const void *))
{
    unsigned short *a = base, t;
    unsigned int i, k;

    (void)size;                                                            /* only numbers of cards */
    for (i = 1; i < n; i++) for (k = i; k > 0 && cmp(&a[k - 1], &a[k]) > 0; k--) t = a[k], a[k] = a[k - 1], a[k - 1] = t;
}

int recipe_shows(int id, int which, int *owned)
{
    static RecipeData d;
    static RvCards shown;
    int i, n = 0;

    d.n_main = 6;
    for (i = 0; i < 6; i++) d.main_ids[i] = i < 4 ? id : 4017;
    rv_fill_grid(&shown, &d);
    for (i = 5; i >= 0; i--) if (shown.main[i].id == which) owned[n++] = shown.main[i].owned;
    return n;
}
