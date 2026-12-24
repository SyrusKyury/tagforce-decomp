/* What dl.c needs around it: the copy of words into a list (gfx.c). */
unsigned int *dl_push(unsigned int *list, unsigned int *words, int n)
{
    int i;

    for (i = 0; i < n; i++)
        list[i] = words[i];
    return list + n;
}

unsigned int *dl_push1(unsigned int *list, unsigned int word)
{
    *list = word;
    return list + 1;
}
