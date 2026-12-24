#include <unistd.h>

int main(void)
{
    if (fork() == 0) {
        sleep(300);
        _exit(0);
    }
    sleep(300);
    return 0;
}