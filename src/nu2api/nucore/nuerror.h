#ifndef NUERROR_H
#define NUERROR_H

/* Printed a message in a debug build. The calls are gone from the game, but the files that do not pool their string
 * literals still have the messages. */
static void NuError(const char *fmt, ...) {
}

static void NuWarning(const char *fmt, ...) {
}

#endif
