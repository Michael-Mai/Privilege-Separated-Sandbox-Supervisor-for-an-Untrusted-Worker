#include <unistd.h>

int main(void)
{
    pid_t p = fork();

    if (p == 0) {
        setsid();
        sleep(5);
        _exit(0);
    }
    sleep(5);
    return 0;
}