#include <fcntl.h>
#include <stdio.h>

int main(void)
{
    for (int fd = 3; fd < 64; fd++) {
        if (fcntl(fd, F_GETFD) != -1) {
            printf("ESCAPED leaked fd %d\n", fd);
            return 0;
        }
    }
    return 0;
}