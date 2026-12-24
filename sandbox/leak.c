#include <fcntl.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int fd = open("/etc/hostname", O_RDONLY | O_CLOEXEC);
    
    if (fd < 0) {
        perror("open");
        return 1;
    }

    printf("parent: opened file as fd %d\n", fd);

    pid_t pid = fork();

    if (pid == 0) {
        execl("/bin/ls", "ls", "-l", "/proc/self/fd", NULL);
        return 127;
    }

    int status;
    waitpid(pid, &status, 0);
    return 0;
}