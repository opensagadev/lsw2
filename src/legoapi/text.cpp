// from saga-pc src/legoapi/text.cpp
#include <stdio.h>
#include <string.h>

extern "C" {
#include "gameapi/gui/gamemenu/apimenu.h"
#include "gameapi/gui/gamemenu/apitext.h"
#include "legoapi/areas.h"
#include "legogame/customise.h"
#include "legogame/game.h"
#include "legogame/missions.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/nucore/nufpar.h"
#include "nu2api/nucore/nulang.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"

    extern VARIPTR g_unk0066a3dc;
    extern int g_unk0066a3a0;
    extern int g_unk0370640c;

    unsigned char *NuUTF8CharFromUnicode(unsigned char *dst, u16 character);
    void NuStrUprUTF8(char *dst, char *src);
    void InitAPISTrings(void);
}
#include "legoapi/text.h"

#define TEXT_COUNT 0x621
#define FIRST_FRENCH_JOYSTICK 0x481

/* A text of the menus, and which of the game's replaces it. */
typedef struct APITEXT {
    char **text;
    int id;
} APITEXT;

char *txt_NULL = "?";
char *txt_UNKNOWN = "?";
/* The short names of the directions of a joystick. */
char *g_unk0064f6e4[12] = {"J1 GAUCHE",   "J1 DROITE",   "J1 HAUT",       "J1 BAS",        "J1 Z HAUT",   "J1 Z BAS",
                           "J1 Z GAUCHE", "J1 Z DROITE", "J1 HAT GAUCHE", "J1 HAT DROITE", "J1 HAT HAUT", "J1 HAT BAS"};
int g_unk0064f714 = 1;
signed char g_unk0064f718[][2] = {{1, 2}, {2, 3}, {4, 4}, {5, 5}, {3, 6}, {8, 7}, {-1, -1}};

float TextCrawlScaleX = 0.01f;
float TextCrawlScaleY = 0.015f;
float TextCrawlLineWidth = 7.0f;
float TextCrawlLineSpacing = 1.3f;
NUVEC TextCrawlOffset = {0.0f, -1.0f, 10.0f};
int TextCrawlBlue = 255;
unsigned int TextCrawlGreen = 111;
u16 TextCrawlRotateX = 10922;
int g_unk0064f750 = 1; /* whether the text is drawn */

int g_unk036f6110;
unsigned char *g_unk036f6114; /* where the texts begin */
NUMTX TextCrawlMatrix;
char g_unk0066bdc0[256];
NUQFNT *g_unk0066bec0;
u16 TextCrawlRotateY;
u16 TextCrawlRotateZ;
unsigned int TextCrawlRed;
extern "C" {
    int g_unk0066bed0; /* whether the player chooses the language first */
}
float TextCrawlTime;

extern "C" {

    void LoadFont(char *path, VARIPTR *buffer, VARIPTR *end) {
        create_qfont3dz = 1;
        g_unk0066bec0 = LoadGameFont(path, path, buffer, end, 1);
    }

    void InitTextStrings(void) {
        memset(TTab, 0, TEXT_COUNT * sizeof(char *));
        TTab[0] = txt_NULL;
        TTab[1] = txt_UNKNOWN;
        TTab[2] = apitxt_ENGLISH;
        TTab[3] = apitxt_FRENCH;
        TTab[4] = apitxt_GERMAN;
        TTab[5] = apitxt_ITALIAN;
        TTab[6] = apitxt_SPANISH;
        TTab[7] = apitxt_DANISH;
    }
}

void LoadSingleTextFile(unsigned char *path, unsigned char **buffer) {
    unsigned char *out = *buffer;
    NUFPAR *parser = NuFParCreate((char *)path);
    char *text;
    int index;
    int i;

    if (parser != NULL) {
        if (parser->unicode != 0) {
            while (NuFParGetLineW(parser) != 0) {
                index = NuFParGetInt(parser);
                if (index > 0 && index < TEXT_COUNT) {
                    NUWCHAR *word;
                    int length;

                    NuFParGetWordW(parser);
                    word = (NUWCHAR *)parser->wbuff;
                    length = NuStrLenW(word);
                    if (length > 0) {
                        TTab[index] = (char *)out;
                        i = length;
                        do {
                            out = NuUTF8CharFromUnicode(out, *word++);
                        } while (--i != 0);
                        *out++ = '\0';
                    }
                }
            }
        } else if (parser->utf8 != 0) {
            while (NuFParGetLine(parser) != 0) {
                NuFParGetWord(parser);
                if (parser->wbuff[0] != '\0') {
                    index = NuAToI(parser->wbuff);
                    if (index > 0 && index < TEXT_COUNT) {
                        NuFParGetWord(parser);
                        int length = NuStrLen(parser->wbuff);

                        if (TTab[index] == NULL) {
                            TTab[index] = (char *)out;
                            if (NuLanguageGet() == 2 && index >= FIRST_FRENCH_JOYSTICK && index <= FIRST_FRENCH_JOYSTICK + 11) {
                                length = NuStrLen(g_unk0064f6e4[index - FIRST_FRENCH_JOYSTICK]);
                                NuStrCpy(g_unk0066bdc0, parser->wbuff);
                                NuStrCpy(TTab[index], g_unk0064f6e4[index - FIRST_FRENCH_JOYSTICK]);
                            } else {
                                NuStrCpy(TTab[index], parser->wbuff);
                            }
                            out += length + 1;
                        }
                    }
                }
            }
        } else {
            while (NuFParGetLine(parser) != 0) {
                index = NuFParGetInt(parser);
                if (index > 0 && index < TEXT_COUNT) {
                    unsigned char *word;
                    int length;

                    NuFParGetWord(parser);
                    word = (unsigned char *)parser->wbuff;
                    length = NuStrLen((char *)word);
                    if (length > 0) {
                        TTab[index] = (char *)out;
                        i = length;
                        do {
                            if (*word < 0x80) {
                                *out++ = *word;
                            } else {
                                u16 character = *word;

                                out = NuUTF8CharFromUnicode(out, character);
                            }
                            ++word;
                        } while (--i != 0);
                        *out++ = '\0';
                    }
                }
            }
        }
        NuFParDestroy(parser);
    }
    *buffer = out;
    text = TTab[1157];
    TTab[1157] = TTab[1159];
    TTab[1159] = text;
    text = TTab[1158];
    TTab[1158] = TTab[1160];
    TTab[1160] = text;
}

extern "C" {

    void LoadTextStrings(void) {
        char path[256];
        unsigned char *buffer;

        g_unk036f6114 = g_unk0066a3dc.u8;
        buffer = g_unk0066a3dc.u8;
        switch (g_unk0064f714) {
            case 2:
                NuStrCpy(path, "stuff\\text\\french.txt");
                break;
            case 4:
                NuStrCpy(path, "stuff\\text\\german.txt");
                break;
            case 5:
                NuStrCpy(path, "stuff\\text\\italian.txt");
                break;
            case 3:
                NuStrCpy(path, "stuff\\text\\spanish.txt");
                break;
            case 8:
                NuStrCpy(path, "stuff\\text\\danish.txt");
                break;
            case 0:
                NuStrCpy(path, "stuff\\text\\japanese.txt");
                break;
            case 11:
                NuStrCpy(path, "stuff\\text\\polish.txt");
                break;
            case 12:
                NuStrCpy(path, "stuff\\text\\russian.txt");
                break;
            default:
                NuStrCpy(path, "stuff\\text\\english.txt");
                break;
        }
        LoadSingleTextFile((unsigned char *)path, &buffer);
        g_unk0066a3dc.voidptr = (void *)(((unsigned int)buffer + 3) & ~3);
        if (TTab[816] != NULL) {
            NuStrCpy(Game.weirdo_names[0], TTab[816]);
        }
        if (TTab[817] != NULL) {
            NuStrCpy(Game.weirdo_names[1], TTab[817]);
        }
        FinishWeirdoNames(-1);
        if (g_unk0066a3a0 == 0) {
            APITEXT texts[] = {
                {&apiGameName, 20},
                {&apitxt_YES, 717},
                {&apitxt_NO, 721},
                {&apitxt_GAMESAVING, 794},
                {&apitxt_GAMELOADING, 835},
                {&apitxt_FAILEDTOLOAD, 777},
                {&apitxt_FAILEDTOSAVE, 778},
                {&apitxt_FAILEDTOOVERWRITE, 855},
                {&apitxt_FORMATTINGCOMPLETE, 785},
                {&apitxt_GAMESAVED, 775},
                {&apitxt_GAMELOADED, 774},
                {&apitxt_NEWSAVE, 1255},
                {&apitxt_CORRUPTLOAD, 836},
                {&apitxt_OK, 837},
                {&apitxt_CANCEL, 728},
                {&apitxt_GAMEOVERWRITING, 854},
                {&apitxt_SAVEGAME, 758},
                {&apitxt_FORMATTING, 773},
                {&apitxt_DELETING, 772},
                {&apitxt_DELETEGAME, 759},
                {&apitxt_CONFIRMSAVE, 766},
                {&apitxt_CONFIRMOVERWRITE, 769},
                {&apitxt_LOADGAME, 757},
                {&apitxt_CONFIRMLOAD, 765},
                {&apitxt_SLOT, 838},
                {&apitxt_PRESENT, 839},
                {&apitxt_EMPTY, 753},
                {&apitxt_NOSPACE, 847},
                {&apitxt_AUTOSAVE_ENABLED, 1246},
                {&apitxt_DOYOUWANTTOSTART, 845},
                {&apitxt_DOYOUWANTTOABORT, 897},
                {&apitxt_DOYOUWANTTOABORTLOAD, 898},
                {&apitxt_RETRY, 715},
                {&apitxt_CONTINUE, 714},
                {&apitxt_NOTENOUGHSPACE, 789},
                {&apitxt_NODATAAVAILABLE, 1252},
                {NULL, 0},
            };
            int i;

            for (i = 0; texts[i].text != NULL; ++i) {
                if (texts[i].id != -1 && TTab[texts[i].id] != NULL) {
                    *texts[i].text = TTab[texts[i].id];
                }
            }
        }
        Customise_InitNames();
        InitAPISTrings();
    }

    void CountLanguages(void) {
        g_unk036f6110 = 0;
        while (g_unk0064f718[g_unk036f6110][0] != -1) {
            ++g_unk036f6110;
        }
    }

    void NewLanguage(int language) {
        g_unk0064f714 = language;
    }

    void InitLoadText(int restart) {
        if (QFont3DZ == NULL) {
            return;
        }
        NuMtxSetRotationX(&TextCrawlMatrix, TextCrawlRotateX);
        NuMtxRotateY(&TextCrawlMatrix, TextCrawlRotateY);
        NuMtxRotateZ(&TextCrawlMatrix, TextCrawlRotateZ);
        NuMtxTranslate(&TextCrawlMatrix, &TextCrawlOffset);
        if (restart != 0) {
            TextCrawlTime = 0.0f;
        }
    }

    /* The yellow text that flies away while a level loads. */
    void DrawLoadText(int area_id, float dt, int full, float alpha) {
        char *lines[4];
        NUMTX matrix;
        char upper[64];
        char chapter[64];
        NUWCHAR encoded[1024];
        AREA_DATA *area;
        char *text;
        int text_id;
        int episode_index;
        int area_index;
        int paragraph_count;
        int id;
        int i;
        unsigned int red;
        unsigned int green;
        unsigned int colour;
        float alpha_scale;
        float scale;
        float y;

        NuQFntSetJustifiedTolerances(1.2f, 1.2f);
        if (QFont3DZ == NULL || g_unk0064f750 == 0 || (full == 0 && TextCrawlTime >= 60.0f)) {
            return;
        }
        if (area_id != -1) {
            area = &AData[area_id];
            episode_index = area->episode_index;
            text_id = area->text_id;
            area_index = area->area_index;
        } else {
            area = NULL;
            text_id = -1;
            area_index = -1;
            episode_index = -1;
        }
        lines[0] = NULL;
        lines[1] = NULL;
        lines[2] = NULL;
        lines[3] = NULL;
        if (MissionMode != 0 && CurrentMission != NULL) {
            id = CurrentMission->name_id;
            if (id != -1 && TTab[id] != NULL) {
                NuStrUprUTF8(upper, TTab[id]);
                lines[3] = upper;
            }
            text_id = CurrentMission->text_id;
        } else if (area_id == 27) {
            lines[0] = NULL;
            lines[1] = TTab[575];
        } else if (episode_index != -1) {
            if (EDataList[episode_index].name_id != -1) {
                lines[0] = TTab[EDataList[episode_index].name_id];
            }
            if (EDataList[episode_index].text_id != -1) {
                lines[1] = TTab[EDataList[episode_index].text_id];
            }
            if (area_index != -1) {
                if ((area->flags & 4) != 0) {
                    if ((area->flags & 1) != 0) {
                        lines[2] = TTab[68];
                    } else {
                        lines[2] = TTab[67];
                    }
                } else {
                    sprintf(chapter, "%s %i", TTab[60], area_index + 1);
                    lines[2] = chapter;
                }
                id = area->name_id;
                if (id != -1) {
                    NuStrUprUTF8(upper, TTab[id]);
                    lines[3] = upper;
                }
            }
        }
        TextCrawlTime += dt;
        if (TextCrawlTime >= 60.0f) {
            if (full == 0) {
                return;
            }
            TextCrawlTime = 0.0f;
        }
        NuMtxMul(&matrix, &TextCrawlMatrix, NuCameraGetMtx());
        NuQFntSet((VUFNT *)QFont3DZ);
        NuQFntSetMtx(QFont3DZ, &matrix);
        NuQFntPushPrintMode((NUQFNT_PRINTMODE)4);
        NuQFntSetCoordinateSystem((NUQFNT_CSMODE)4);
        alpha_scale = 128.0f;
        green = TextCrawlGreen;
        red = TextCrawlRed;
        if (full == 0 && TextCrawlTime >= 55.0f) {
            scale = 1.0f - (TextCrawlTime - 55.0f) * 0.2f;
            alpha_scale = scale * 128.0f;
            green = (unsigned int)(TextCrawlGreen * scale);
            red = (unsigned int)(TextCrawlRed * scale);
        }
        colour = ((((((int)(alpha_scale * alpha) << 8) | (red & 0xff)) << 8) | (green & 0xff)) << 8) | (TextCrawlBlue & 0xff);
        NuQFntSetColour(QFont3DZ, colour);
        y = TextCrawlTime * 0.4f - 4.5f;
        if (GAMEDEMO != 0 || g_unk0370640c == 0) {
            if (lines[0] != NULL) {
                NuQFntSetScale(QFont3DZ, TextCrawlScaleX, TextCrawlScaleY);
                Text3DStringEncode((unsigned char *)lines[0], encoded);
                NuQFntMove((VUFNT *)QFont3DZ, NuQFntPrintLenW(QFont3DZ, encoded) * -0.5f, y, 0.0f);
                NuQFntPrintW(QFont3DZ, encoded);
                y += NuQFntHeight(QFont3DZ) * 1.75f;
            }
            if (lines[1] != NULL) {
                NuQFntSetScale(QFont3DZ, TextCrawlScaleX, TextCrawlScaleY * 2.0f);
                Text3DStringEncode((unsigned char *)lines[1], encoded);
                NuQFntMove((VUFNT *)QFont3DZ, NuQFntPrintLenW(QFont3DZ, encoded) * -0.5f, y, 0.0f);
                NuQFntPrintW(QFont3DZ, encoded);
                y += NuQFntHeight(QFont3DZ) * 1.75f;
            }
        }
        if (lines[2] != NULL) {
            NuQFntSetScale(QFont3DZ, TextCrawlScaleX, TextCrawlScaleY);
            Text3DStringEncode((unsigned char *)lines[2], encoded);
            NuQFntMove((VUFNT *)QFont3DZ, NuQFntPrintLenW(QFont3DZ, encoded) * -0.5f, y, 0.0f);
            NuQFntPrintW(QFont3DZ, encoded);
            y += NuQFntHeight(QFont3DZ) * 1.75f;
        }
        if (lines[3] != NULL) {
            NuQFntSetScale(QFont3DZ, TextCrawlScaleX, TextCrawlScaleY * 2.0f);
            Text3DStringEncode((unsigned char *)lines[3], encoded);
            NuQFntMove((VUFNT *)QFont3DZ, NuQFntPrintLenW(QFont3DZ, encoded) * -0.5f, y, 0.0f);
            NuQFntPrintW(QFont3DZ, encoded);
            y += NuQFntHeight(QFont3DZ) * 1.75f;
        }
        if (text_id != -1) {
            NuQFntSetScale(QFont3DZ, TextCrawlScaleX, TextCrawlScaleY);
            i = 0;
            if (MissionMode != 0 && CurrentMission != NULL) {
                paragraph_count = 3;
            } else {
                paragraph_count = area != NULL && (area->flags & 4) != 0 ? 3 : 5;
            }
            for (; i < paragraph_count; ++i, ++text_id) {
                if (TTab[text_id] == NULL || *TTab[text_id] == '\0') {
                    break;
                }
                text = TTab[text_id == 401 && g_unk0064f714 == 1 && g_unk0066bed0 != 0 ? 404 : text_id];
                if (text != NULL) {
                    Text3DStringEncode((unsigned char *)text, encoded);
                    y += NuQFntPrintJustifiedW((VUFNT *)QFont3DZ, encoded, TextCrawlLineWidth * -0.5f, y, 0.0f, TextCrawlScaleX,
                                               TextCrawlScaleY, TextCrawlLineWidth, TextCrawlLineSpacing, colour, &matrix);
                    y += NuQFntHeight(QFont3DZ);
                }
            }
        }
        NuQFntPopPrintMode();
    }

    void Text_InsertCommasIntoNumber(char *number, char *text, int length) {
        char separator = ',';
        int count;
        int output;
        int digit;

        if (g_unk0064f714 == 2) {
            separator = ' ';
        } else if (g_unk0064f714 != 1) {
            separator = '.';
        }
        if (length < 0) {
            count = NuStrLen(number);
        } else {
            count = length;
        }
        output = 0;
        for (digit = 0; digit < count; ++digit) {
            text[output++] = number[digit];
            if (count - digit - 1 != 0 && (count - digit - 1) % 3 == 0) {
                text[output++] = separator;
            }
        }
        text[output] = '\0';
    }

    void Text_MakeScore(unsigned int score, char *text) {
        char digits[64];
        char *end = &digits[63];
        char *first = end - 1;
        *end = '\0';
        *first = (char)('0' + score % 10);
        score /= 10;
        while (score != 0) {
            *--first = (char)('0' + score % 10);
            score /= 10;
        }

        Text_InsertCommasIntoNumber(first, text, end - first);
    }

    void Text_MakeTime(float time, int show_hours, int show_minutes, int show_hundredths, char *text) {
        int hours;
        int minutes;
        int seconds;
        int hundredths;

        if (time < 0.0f) {
            time = 0.0f;
        }
        if (show_hours != 0) {
            hours = (int)(time / 3600.0f);
            minutes = (int)NuFmod(time / 60.0f, 60.0f);
        } else {
            hours = 0;
            minutes = (int)(time / 60.0f);
        }
        if (show_hours != 0 || show_minutes != 0) {
            seconds = (int)NuFmod(time, 60.0f);
        } else {
            seconds = (int)time;
        }
        hundredths = (int)(NuFmod(time, 1.0f) * 100.0f);
        if (text == NULL) {
            return;
        }
        if (show_hours != 0) {
            if (show_hundredths != 0) {
                sprintf(text, "%i:%.2i:%.2i.%.2i", hours, minutes, seconds, hundredths);
            } else {
                sprintf(text, "%i:%.2i:%.2i", hours, minutes, seconds);
            }
        } else if (show_minutes != 0) {
            if (show_hundredths != 0) {
                sprintf(text, "%i:%.2i.%.2i", minutes, seconds, hundredths);
            } else {
                sprintf(text, "%i:%.2i", minutes, seconds);
            }
        } else if (show_hundredths != 0) {
            sprintf(text, "%i.%.2i", seconds, hundredths);
        } else {
            sprintf(text, "%i", seconds);
        }
    }
}
