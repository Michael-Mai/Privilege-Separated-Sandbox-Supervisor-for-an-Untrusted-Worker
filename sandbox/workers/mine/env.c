#include <stdio.h>

extern char **environ;

int main(void)
{
    for (char **e = environ; *e != NULL; e++)
        if ((*e)[0] != 'P')
            printf("ESCAPED %s\n", *e);
    return 0;
}