// from saga-pc src/legoapi/credits.cpp
#include "legoapi/text.h"
#include "legoapi/levels.h"
#include "legoapi/world.h"
#include "legogame/game.h"

extern "C" {
#include "gameapi/gui/gamemenu/apitext.h"
#include "nu2api/nucore/nufpar.h"
#include "nu2api/nucore/nustring.h"
}

#include <stdio.h>

#define CREDIT_HEADING 0
#define CREDIT_COMPANY 1
#define CREDIT_TITLE 2
#define CREDIT_NAME 3
#define CREDIT_CREDIT 4

typedef struct CreditEntry {
    char *text;              /* 0x00 */
    float x;                 /* 0x04 */
    float y;                 /* 0x08 */
    float scale;             /* 0x0c */
    unsigned char red;       /* 0x10 */
    unsigned char green;     /* 0x11 */
    unsigned char blue;      /* 0x12 */
    unsigned char alignment; /* 0x13 */
    signed char type;        /* 0x14, CREDIT_ */
} CreditEntry;

extern "C" {
    extern int COMPLETIONPOINTS;
    extern unsigned char LevFlag[];
    void ResetStarFieldColours(void);
}

static float g_unk00661bdc;
extern "C" {
    CreditEntry *CreditList;
    float CreditsTime;
    float CreditsFinishedTime;
    float CreditsAlpha;
}

extern "C" {
    float CreditsEndTime = 360.0f;
    i16 g_unk00641c98[3] = {-1, -1, -1};
}

static void *CreditBufferAlloc(VARIPTR *buffer, VARIPTR *end, int size) {
    void *memory = NULL;

    if (buffer && end && buffer->intaddr + size < end->intaddr) {
        memory = (void *)((buffer->intaddr + 15) & ~15);
        buffer->intaddr = ((buffer->intaddr + 15) & ~15) + size;
    }
    return memory;
}

void AddCredit(CreditEntry *credit, char *text, float x, float y, float scale, unsigned char red, unsigned char green, unsigned char blue,
               int alignment, VARIPTR *buffer, VARIPTR *end) {
    char *copy;
    int length;

    if (credit) {
        copy = NULL;
        length = NuStrLen(text);
        if (length) {
            copy = (char *)CreditBufferAlloc(buffer, end, length + 1);
            NuStrCpy(copy, text);
        }
        credit->text = copy;
        credit->x = x;
        credit->y = y;
        credit->scale = scale;
        credit->red = red;
        credit->green = green;
        credit->blue = blue;
        credit->alignment = alignment;
    }
}

void LoadCredits(VARIPTR *buffer, VARIPTR *end) {
    char filename[256];
    CreditEntry *credit;
    CreditEntry *previous;
    NUFPAR *parser;
    float y;

    credit = NULL;
    previous = NULL;
    NuStrCpy(filename, "stuff\\text\\pc_english_credits.txt");
    parser = NuFParCreate(filename);
    if (parser) {
        g_unk00661bdc = 0.0f;
        y = 0.0f;
        while (NuFParGetLine(parser)) {
            if (!credit) {
                credit = (CreditEntry *)CreditBufferAlloc(buffer, end, 0x30000);
                CreditList = credit;
            } else {
                previous = credit;
                credit++;
            }
            NuFParGetWord(parser);
            if (parser->wbuff[0]) {
                credit->type = NuAToI(parser->wbuff);
                NuFParGetWord(parser);
                if (parser->wbuff[0]) {
                    switch (credit->type) {
                        case CREDIT_HEADING:
                            if (!previous || previous->type != CREDIT_COMPANY) {
                                y += 0.4f / 0.6f * 0.2f;
                            }
                            AddCredit(credit, parser->wbuff, 0.0f, y, 0.4f, 255, 191, 0, 1, buffer, end);
                            y += 0.4f / 0.6f * 0.2f;
                            y += 0.1f;
                            break;
                        case CREDIT_COMPANY:
                            if (previous && previous->type != CREDIT_HEADING) {
                                y += 0.2f;
                            }
                            AddCredit(credit, parser->wbuff, 0.0f, y, 0.6f, 0, 255, 0, 1, buffer, end);
                            y += 0.2f;
                            break;
                        case CREDIT_TITLE:
                            AddCredit(credit, parser->wbuff, -0.015f, y, 0.35f, 0, 127, 255, 9, buffer, end);
                            break;
                        case CREDIT_NAME:
                            AddCredit(credit, parser->wbuff, 0.015f, y, 0.4f, 255, 255, 0, 3, buffer, end);
                            y += 0.4f / 0.6f * 0.2f;
                            break;
                        case CREDIT_CREDIT:
                            AddCredit(credit, parser->wbuff, 0.0f, y, 0.45f, 0, 255, 255, 1, buffer, end);
                            y += 0.45f / 0.6f * 0.2f;
                            break;
                    }
                }
            }
            g_unk00661bdc = y + 2.2f;
        }
        NuFParDestroy(parser);
    }
}

extern "C" void InitCredits(void) {
    LoadCredits(&WORLD->giz_buffer, &WORLD->buffer_end);
    CreditsAlpha = 1.0f;
    CreditsTime = 0.0f;
    CreditsFinishedTime = 0.0f;
    if (LastLData != 0xb3) {
        ResetStarFieldColours();
    }
}

extern "C" void DrawCredits(CreditEntry *credit, float time) {
    char percentage[32];
    float offset;
    float width;
    float x;
    float y;
    int alpha;
    int points;

    alpha = CreditsAlpha * 128.0f;
    if (!LevFlag[0]) {
        offset = time / CreditsEndTime;
        offset *= g_unk00661bdc;
        while (credit->text) {
            if (offset >= credit->y && offset <= credit->y + 2.2f) {
                y = -1.0f - (credit->y - offset);
                width = credit->type == CREDIT_TITLE || credit->type == CREDIT_NAME ? 0.825f : 1.65f;
                SmartTextEx((unsigned char *)credit->text, credit->x, y, 1.0f, credit->scale, credit->scale, credit->scale,
                            credit->alignment, credit->red, credit->green, credit->blue, width, 1, NULL, 0, alpha);
            }
            credit++;
        }
    } else {
        points = Game.completion_points * 100;
        sprintf(percentage, "%.1f%%", (float)points / COMPLETIONPOINTS);
        x = 0.0f;
        if (LevFlag[0] == 1) {
            x = (x - 0.1f) * CreditsAlpha;
            x += 0.1f;
        } else if (LevFlag[0] == 3) {
            x = -((1.0f - CreditsAlpha) * 0.1f);
        }
        SmartTextEx((unsigned char *)percentage, x, 0.0f, 1.0f, 1.75f, 1.75f, 1.75f, 0, 255, 191, 0, 1.7f, 1, NULL, 0, alpha * 0.25f);
    }
}
