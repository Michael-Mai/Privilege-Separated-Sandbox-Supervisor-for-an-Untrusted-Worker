#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    size_t chunk = 16UL * 1024 * 1024;
    size_t total = 0;

    while (total < 512UL * 1024 * 1024) {
        char *p = malloc(chunk);

        if (p == NULL) {
            puts("blocked at memory limit");
            return 0;
        }
        memset(p, 1, chunk);
        total += chunk;
    }

    puts("ESCAPED");
    return 0;
}