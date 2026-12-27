#include "hello/greeting.h"
#include "hello/text.h"

#include <stdio.h>

int main(int argc, char **argv) {
    if (argc < 2) {
        Greet("world");
    }
    for (int i = 1; i < argc; i++) {
        Greet(argv[i]);
    }
    printf("%d greeted, checksum %08x\n", CountGreeted(), Checksum("hello"));
    return 0;
}
