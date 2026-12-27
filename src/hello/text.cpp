#include "hello/text.h"

#include <stdio.h>

void MakeGreeting(char *out, int size, const char *name) {
    _snprintf(out, size - 1, "Hello, %s!", name);
    out[size - 1] = '\0';
}
