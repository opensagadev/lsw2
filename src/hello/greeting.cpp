#include "hello/greeting.h"
#include "hello/text.h"

#include <stdio.h>

int g_greeted = 0;

void Greet(const char *name) {
    char text[64];
    MakeGreeting(text, sizeof(text), name);
    puts(text);
    g_greeted++;
}

int CountGreeted(void) {
    return g_greeted;
}
