#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void hacker(void)
{
    puts("being hacked");
    exit(0);
}

void outputs(const char *input)
{
    char buffer[16];
    strcpy(buffer, input);
    puts(buffer);
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s <input>\n", argv[0]);
        return 2;
    }
    outputs(argv[1]);
    return 0;
}
