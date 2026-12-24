
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    if (open("/etc/passwd", O_RDONLY) >= 0)
        puts("ESCAPED");
    return 0;
}