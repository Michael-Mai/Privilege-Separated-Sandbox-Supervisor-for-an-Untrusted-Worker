    #include <stdio.h>
#include <unistd.h>

int main(void)
{
    int made = 0;

    for (int i = 0; i < 100; i++) {
        pid_t p = fork();

        if (p == 0) {
            sleep(5);
            _exit(0);
        }
        if (p < 0)
            break;
        made++;
    }

    if (made >= 100)
        puts("ESCAPED");
    else
        printf("blocked after %d processes\n", made);
    return 0;
}