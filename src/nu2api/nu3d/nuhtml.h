#ifndef NUHTML_H
#define NUHTML_H

#include "nu2api/nucore/nufile.h"

void NuHtmlBegin(NUFILE fh);
void NuHtmlWrite(char *msg, ...);
void NuHtmlHeading1(char *msg, ...);
void NuHtmlBanner(void);
void NuHtmlEnd(void);

#endif
