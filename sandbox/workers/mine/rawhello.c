#include <unistd.h>

int main(void)
{
    static const char m[] = "hello\n";

    return write(1, m, sizeof m - 1) < 0;
}
