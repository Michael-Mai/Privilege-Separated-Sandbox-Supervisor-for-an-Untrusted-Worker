#include <stdio.h>
#include <unistd.h>

#include "identity.h"

int main(void)
{
    if (identity_setup() != 0) {
        perror("identity_setup");
        return 1;
    }

    execl("/usr/bin/id", "id", NULL);
    return 127;
}