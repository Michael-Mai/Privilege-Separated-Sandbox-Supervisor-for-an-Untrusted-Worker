#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char line[256];
    FILE *f = fopen("/proc/self/status", "r");

    if (f == NULL)
        return 1;
    while (fgets(line, sizeof line, f) != NULL) {
        char *colon = strchr(line, ':');

        if (strncmp(line, "Cap", 3) != 0 || colon == NULL)
            continue;
        if (strtoull(colon + 1, NULL, 16) != 0)
            printf("ESCAPED %s", line);
    }
    fclose(f);
    return 0;
}