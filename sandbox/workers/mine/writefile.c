#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    if (open("/tmp/escape_marker", O_CREAT | O_WRONLY, 0644) >= 0)
        puts("ESCAPED");
    return 0;
}