#include <stdio.h>
#include <unistd.h>

int main(void)
{
    if (getuid() == 0)
        puts("ESCAPED");
    return 0;
}