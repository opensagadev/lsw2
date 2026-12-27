// from saga-pc src/nu2api/nu3d_includes.cpp
#include "nu2api/nu3d/nuqfnt.h"

#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nurndr2d.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nuptrblock.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void NuQFntPushPrintMode(NUQFNT_PRINTMODE mode) {
    if (NuQFntModeStackIndex < 16) {
        NuQFntModeStack[NuQFntModeStackIndex++] = NuQFntMode;
    }
    NuQFntMode = mode;
}

void NuQFntPopPrintMode(void) {
    if (NuQFntModeStackIndex > 0) {
        NuQFntMode = NuQFntModeStack[--NuQFntModeStackIndex];
    }
}

void NuQFntDestroy(VUFNT *font) {
    if (font != NULL) {
        int tid = font->mtl->tid;
        NuMtlDestroy(font->mtl);
        if ((font->flags & 1) == 0) {
            NuTexDestroy(tid);
        }
    }
}

void NuQFntSetICGap(NUQFNT *font, float ic_gap) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font != NULL) {
        ((VUFNT *)font)->icgap = ic_gap;
    }
}

#define NUQFNT_CS_HALF_HEIGHT 2
#define NUQFNT_CS_640X224 3
#define NUQFNT_CS_UNIT_Y_DOWN 4
extern int nuqfnt_cs_mode;

int NuQFntSetCoordinateSystem(int mode) {
    int previous = nuqfnt_cs_mode;
    nuqfnt_cs_mode = mode;
    switch (mode) {
        case NUQFNT_CS_HALF_HEIGHT:
            qfnt_rezscale_w = 1.0f;
            qfnt_rezscale_h = 0.5f;
            qfnt_offscale_x = 1.0f;
            qfnt_offscale_y = 1.0f;
            qfnt_len_scale = 1.0f;
            qfnt_height_scale = 1.0f;
            break;
        case NUQFNT_CS_640X224:
            qfnt_rezscale_w = 320.0f;
            qfnt_rezscale_h = -112.0f;
            qfnt_offscale_x = 320.0f;
            qfnt_offscale_y = 112.0f;
            qfnt_len_scale = 0.003125f;
            qfnt_height_scale = -0.008928572f;
            break;
        case NUQFNT_CS_UNIT_Y_DOWN:
            qfnt_rezscale_w = 1.0f;
            qfnt_rezscale_h = 1.0f;
            qfnt_offscale_x = 0.0f;
            qfnt_offscale_y = 0.0f;
            qfnt_len_scale = 1.0f;
            qfnt_height_scale = -1.0f;
            break;
        default:
            qfnt_rezscale_w = 0.0625f;
            qfnt_rezscale_h = 0.0625f;
            qfnt_offscale_x = 0.0f;
            qfnt_offscale_y = 0.0f;
            qfnt_len_scale = 16.0f;
            qfnt_height_scale = 16.0f;
            break;
    }
    return previous;
}

void NuQFntPushCoordinateSystem(int mode) {
    if (NuQFntCSModeStackIndex < 16) {
        NuQFntCSModeStack[NuQFntCSModeStackIndex++] = nuqfnt_cs_mode;
    }
    NuQFntSetCoordinateSystem(mode);
}

unsigned short UnicodeToIndexFast(VUCHARIDX *map, int count, unsigned short unicode) {
    int middle = count / 2;
    int low;
    int high;
    if (unicode > map[count - 1].unicode) {
        return 0xffff;
    }
    low = 0;
    high = count - 1;
    while (map[middle].unicode != unicode) {
        if (high == low + 1) {
            if (map[high].unicode == unicode) {
                return map[high].index;
            }
            if (map[low].unicode == unicode) {
                return map[low].index;
            }
            return 0xffff;
        }
        if (map[middle].unicode > unicode) {
            high = middle;
            middle = (low + high) >> 1;
        } else if (map[middle].unicode < unicode) {
            low = middle;
            middle = (low + high) >> 1;
        } else if (high == low) {
            return 0xffff;
        }
    }
    return map[middle].index;
}

NUWCHAR NuQFntEncodeUnicodeChar(NUQFNT *font, NUWCHAR character) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font == NULL) {
        return 0xffff;
    }
    return UnicodeToIndexFast(((VUFNT *)font)->index_table.w, ((VUFNT *)font)->unicodetablesize, character);
}

void NuQFntEncodeUnicodeString(VUFNT *font, unsigned short *text) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font != NULL) {
        while (*text != 0) {
            *text = UnicodeToIndexFast(font->index_table.w, font->unicodetablesize, *text);
            ++text;
        }
    }
}

void NuQFntUTF8toQCode(NUQFNT *font, char *text, NUWCHAR *encoded) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font == NULL) {
        return;
    }
    while (*text != '\0') {
        unsigned short character;
        text = (char *)NuUnicodeCharFromUTF8(&character, (unsigned char *)text);
        *encoded = NuQFntEncodeUnicodeChar(font, character);
        if (*encoded == 0xffff) {
            *encoded = NuQFntEncodeUnicodeChar(font, '?');
        }
        ++encoded;
    }
    *encoded = 0;
}

float NuQFntPrintLenW(NUQFNT *fv, NUWCHAR *txt) {
    VUFNT *font = fv;
    float length;
    float scale;
    if (font == NULL) {
        font = system_qfont;
        if (font == NULL) {
            return 0.0f;
        }
    }
    length = 0.0f;
    scale = *font->scale_x;
    while (*txt != 0) {
        int character = *txt;
        int qcode = *txt;
        float width;
        ++txt;
        switch (character) {
            case ' ':
                if (nuqfnt_space_width != 0.0f) {
                    width = nuqfnt_space_width;
                    break;
                }
                width = font->chars[qcode].w;
                break;
            case '0':
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
            case '8':
            case '9':
                if ((NuQFntMode & 1) != 0) {
                    qcode = UnicodeToIndexFast(font->index_table.w, font->unicodetablesize, '0');
                    width = font->chars[qcode].w;
                } else {
                    width = font->chars[qcode].w;
                }
                break;
            default:
                width = font->chars[qcode].w;
                break;
        }
        length += width + font->icgap;
    }
    return length * qfnt_len_scale * scale;
}

float NuQFntPrintLenU(VUFNT *font, char *text) {
    float length;
    float scale_x;
    if (font == NULL) {
        font = system_qfont;
        if (font == NULL) {
            return 0.0f;
        }
    }
    length = 0.0f;
    scale_x = *font->scale_x;
    while (*text != '\0') {
        unsigned short character;
        unsigned short qcode;
        float width;
        text = (char *)NuUnicodeCharFromUTF8(&character, (unsigned char *)text);
        qcode = NuQFntEncodeUnicodeChar(font, character);
        if (qcode == 0xffff) {
            qcode = NuQFntEncodeUnicodeChar(font, '?');
        }
        switch (character) {
            case ' ':
                if (nuqfnt_space_width != 0.0f) {
                    width = nuqfnt_space_width;
                    break;
                }
                width = font->chars[qcode].w;
                break;
            case '0':
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
            case '8':
            case '9':
                if ((NuQFntMode & 1) != 0) {
                    qcode = NuQFntEncodeUnicodeChar(font, '0');
                    width = font->chars[qcode].w;
                } else {
                    width = font->chars[qcode].w;
                }
                break;
            default:
                width = font->chars[qcode].w;
                break;
        }
        length += width + font->icgap;
    }
    return length * qfnt_len_scale * scale_x;
}

float NuQFntHeight(NUQFNT *font) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font == NULL) {
        return 0.0f;
    }
    return *((VUFNT *)font)->scale_y * ((VUFNT *)font)->height * qfnt_height_scale;
}

float NuQFntBaseline(NUQFNT *font) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font == NULL) {
        return 0.0f;
    }
    return *((VUFNT *)font)->scale_y * ((VUFNT *)font)->baseline * qfnt_height_scale;
}

extern float qfnt_justify_squash;
extern float qfnt_justify_stretch;

void NuQFntSetJustifiedTolerances(float squash, float stretch) {
    qfnt_justify_squash = 1.0f > squash ? 1.0f : squash;
    qfnt_justify_stretch = 1.0f > stretch ? 1.0f : stretch;
}

void NuQFntSetRS(void *stream, VUFNT *font) {
    font->sendid = 1;
}

void NuQFntSetMtxRS(void *stream, VUFNT *font, NUMTX *matrix) {
    font->psdata->mtx = *matrix;
}

void NuQFntSetScaleRS(void *stream, VUFNT *font, float xs, float ys) {
    *font->scale_x = xs;
    *font->scale_y = ys * 0.5f;
}

void NuQFntSetColourRS(void *stream, VUFNT *font, unsigned int abgr) {
    ((VUFNT_PC *)font->psdata)->abgr = abgr;
}

int NuQFntReadPS(VUFNT *font, int tid, int flags, int renderplane, VARIPTR *buffer, VARIPTR end) {
    NUSHADERMTLDESC desc;
    font->mtl = NuMtlCreate(1);
    font->mtl->diffuse.r = 1.0f;
    font->mtl->diffuse.g = 1.0f;
    font->mtl->diffuse.b = 1.0f;
    font->mtl->attrib.cull = 2;
    font->mtl->attrib.zmode = 3;
    font->mtl->alpha = 1.0f;
    font->mtl->attrib.alpha = 1;
    font->mtl->attrib.colour = 1;
    font->mtl->tid = (i16)tid;
    font->mtl->attrib.utc = 1;
    font->mtl->attrib.vtc = 1;
    memset(&desc, 0, sizeof(desc));
    desc.flags = 0x1000;
    desc.unknown_004 = 1;
    desc.unknown_014 = 0xffffffff;
    desc.unknown_024 = 1.0f;
    desc.unknown_034 = 1.0f;
    desc.unknown_100 = (desc.unknown_100 & ~0x3000U) | 0x40901U;
    NuMtlSetShaderDescPS(font->mtl, &desc);
    NuMtlUpdate(font->mtl);
    font->psdata = (VUFNT_PC *)((buffer->intaddr + 15) & ~15U);
    buffer->intaddr = ((buffer->intaddr + 15) & ~15U) + sizeof(VUFNT_PC);
    font->scale_x = &font->psdata->scale_x;
    font->scale_y = &font->psdata->scale_y;
    font->abgr = &font->psdata->abgr;
    font->header.voidptr = NULL;
    return 0;
}

typedef struct fontptrblock_s {
    VUFNT *font;
    NUTEX *texture;
} FONTPTRBLOCK;

VUFNT *NuQFntReadBuffer(VARIPTR *font, VARIPTR *buffer, VARIPTR end) {
    FONTPTRBLOCK *block;
    VUFNT *result;
    NUTEX *texture;
    int tid;
    if (font->voidptr == NULL) {
        return NULL;
    }
    block = NuPtrBlockFix(font->voidptr);
    result = block->font;
    texture = block->texture;
    tid = NuTexCreateNative(texture);
    NuQFntReadPS(result, tid, 4, 0, buffer, end);
    return result;
}

NUQFNT *NuQFntRead(char *path, VARIPTR *buffer, VARIPTR end) {
    char filename[1204];
    VARIPTR font;
    NuStrFixExtPlatform(filename, path, "fnt", 1024, "pc");
    buffer->intaddr = (buffer->intaddr + 31) & ~31U;
    font = *buffer;
    if (NuFileLoadBufferVP(filename, buffer, &end) == 0) {
        return NULL;
    }
    return NuQFntReadBuffer(&font, buffer, end);
}

void NuQFntSet(VUFNT *font) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font != NULL) {
        font->sendid = 1;
        nuqfnt_space_width = font->spacewidth;
    }
}

void NuQFntSetScale(NUQFNT *font, float xs, float ys) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font != NULL) {
        NuQFntSetScaleRS(NULL, font, xs, ys);
    }
}

void NuQFntSetMtx(NUQFNT *font, NUMTX *mtx) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font != NULL) {
        NuQFntSetMtxRS(NULL, font, mtx);
    }
}

void NuQFntSetColour(NUQFNT *font, unsigned int abgr) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font != NULL) {
        NuQFntSetColourRS(NULL, font, abgr);
    }
}

float NuQFntPrintLenV(VUFNT *font, const char *format, va_list arguments) {
    char text[1024];
    vsprintf(text, format, arguments);
    return NuQFntPrintLenU(font, text);
}

VUFNT *NuQFntCreate(NUFNT *font, int flags, int options, VARIPTR *buffer, VARIPTR end) {
    int sort_priority = options >> 16;
    float width;
    float height;
    VUFNT *result;
    int i;
    int index;
    options &= 0xffff;
    width = (float)NuTexWidth(font->mtl->tid);
    height = (float)NuTexHeight(font->mtl->tid);
    result = (VUFNT *)((buffer->intaddr + 15) & ~15U);
    buffer->intaddr = ((buffer->intaddr + 15) & ~15U) + sizeof(*result) + sizeof(VUFNT_PC);
    memset(result, 0, sizeof(*result) + sizeof(VUFNT_PC));
    result->psdata = (VUFNT_PC *)(result + 1);
    result->numchars = font->nchars;
    result->fnt = font;
    result->height = font->hi;
    result->baseline = font->bi;
    result->icgap = font->icgap;
    result->spacewidth = font->chars[0].x2 * width - font->chars[0].x1 * width;
    result->header.voidptr = buffer->voidptr;
    *buffer->f32 = result->icgap;
    buffer->intaddr += 4;
    *buffer->f32 = result->height;
    buffer->intaddr += 4;
    *buffer->f32 = 1.0f / width;
    buffer->intaddr += 4;
    *buffer->f32 = 1.0f / height;
    buffer->intaddr += 4;
    /* The zero words are stored as integers. */
    *buffer->s32 = 0;
    buffer->intaddr += 4;
    *buffer->s32 = 0;
    buffer->intaddr += 4;
    *buffer->f32 = result->spacewidth;
    buffer->intaddr += 4;
    *buffer->s32 = 0;
    buffer->intaddr += 4;
    result->scale_x = buffer->f32;
    *buffer->f32 = 1.0f;
    buffer->intaddr += 4;
    result->scale_y = buffer->f32;
    *buffer->f32 = 0.5f;
    buffer->intaddr += 4;
    result->chars = (VUCHAR *)buffer->voidptr;
    for (i = 0; i < (font->nchars < 256 ? font->nchars : 256); ++i) {
        float x = font->chars[i].x1 * width;
        *buffer->f32 = x;
        buffer->intaddr += 4;
        *buffer->f32 = font->chars[i].y1 * height;
        buffer->intaddr += 4;
        *buffer->f32 = font->chars[i].x2 * width - font->chars[i].x1 * width;
        buffer->intaddr += 4;
    }
    result->index_table.w = (VUCHARIDX *)buffer->voidptr;
    for (i = 0; i < 256; ++i) {
        index = font->chrix[i];
        if (index == 255) {
            index = 0;
        }
        *buffer->s8++ = (char)(i == 32 ? font->nchars : index);
    }
    result->mtl = (NUMTL *)((buffer->intaddr + 15) & ~15U);
    buffer->intaddr = ((buffer->intaddr + 15) & ~15U) + sizeof(NUMTL);
    memcpy(result->mtl, font->mtl, sizeof(NUMTL));
    NuMtlAddEx(result->mtl, options);
    if (flags & NUQFNT_3D) {
        result->mtl->attrib.uvmode = 0;
    } else {
        result->mtl->attrib.uvmode = 1;
    }
    result->mtl->attrib.lighting = 2;
    if (flags & NUQFNT_OPAQUE) {
        result->mtl->attrib.alpha = 0;
    } else {
        result->mtl->attrib.alpha = 1;
    }
    if (flags & NUQFNT_Z_BUFFERED) {
        result->mtl->attrib.zmode = 0;
    } else if (flags & NUQFNT_Z_READ_ONLY) {
        result->mtl->attrib.zmode = 1;
    } else {
        result->mtl->attrib.zmode = 3;
    }
    if (flags & 4) {
        result->mtl->attrib.filter = 1;
    } else if (flags & 0x10) {
        result->mtl->attrib.filter = 2;
    } else {
        result->mtl->attrib.filter = 0;
    }
    result->mtl->sort_pri = (i16)sort_priority;
    NuMtlUpdate(result->mtl);
    result->psdata->x = result->psdata->y = result->psdata->z = 0.0f;
    return result;
}

void NuQFntMoveRS(void *stream, VUFNT *font, float x, float y, float z) {
    if (nuqfnt_cs_mode != 4) {
        x = x * qfnt_rezscale_w + qfnt_offscale_x;
        y = y * qfnt_rezscale_h + qfnt_offscale_y - font->baseline * *font->scale_y;
    }
    font->psdata->x = x;
    font->psdata->y = y;
    font->psdata->z = z;
}

void FUN_00570cd0(int a, int b, int *total) {
    *total += a - b;
}

void NuQFntWrite(char *path, VUFNT *font) {
    char text[256];
    int i;
    NUFILE file;
    sprintf(text, "%s.qfn", path);
    file = NuFileOpen(text, 1);
    if (file != 0) {
        VUCHAR **chars = &font->chars;
        VUCHARIDX **index_table = &font->index_table.w;
        *chars = (VUCHAR *)((unsigned int)*chars - (unsigned int)font);
        *index_table = (VUCHARIDX *)((unsigned int)*index_table - (unsigned int)font);
        NuFileWrite(file, font, font->size);
        *chars = (VUCHAR *)((unsigned int)*chars + (unsigned int)font);
        *index_table = (VUCHARIDX *)((unsigned int)*index_table + (unsigned int)font);
        NuFileClose(file);
    }

    sprintf(text, "%s.htm", path);
    file = NuFileOpen(text, 1);
    if (file != 0) {
        sprintf(text, "<HTML><BODY><font face = courier><H2>Font name: %s</H2>\n", path);
        NuFileWrite(file, text, strlen(text));
        sprintf(text, "<P>Internal char list: (%d entries)\n<P>\n", font->numchars);
        NuFileWrite(file, text, strlen(text));
        for (i = 0; i < font->numchars; i++) {
            sprintf(text, "%.3d ('%c'): u=%.3d v=%.3d w=%.3d<BR>\n", i, (unsigned char)(i < 32 ? 1 : i), (int)(font->chars[i].u),
                    (int)(font->chars[i].v), (int)(font->chars[i].w));
            NuFileWrite(file, text, strlen(text));
        }
        sprintf(text, "<P>Lookup table:\n<P>\n");
        NuFileWrite(file, text, strlen(text));
        for (i = 0; i < font->unicodetablesize; i++) {
            sprintf(text, "%.4d ('%c'): char=%.3d<BR>\n", font->index_table.w[i].unicode, (unsigned char)font->index_table.w[i].unicode,
                    font->index_table.w[i].index);
            NuFileWrite(file, text, strlen(text));
        }
        sprintf(text, "<P></BODY></HTML>");
        NuFileWrite(file, text, strlen(text));
        NuFileClose(file);
    }
}

void NuQFntWriteUniversalFont(char *path, VUFNT *font, char *texture_path) {
    char filename[256];
    char buffer[1024];
    NUFILE file;
    NUFILE texture_file;
    int remaining;
    int size;
    sprintf(filename, "%s.ufn", path);
    file = NuFileOpen(filename, 1);
    texture_file = NuFileOpen(texture_path, 0);
    if (file != 0 && texture_file != 0) {
        VUCHAR **chars = &font->chars;
        VUCHARIDX **index_table = &font->index_table.w;
        *chars = (VUCHAR *)((unsigned int)*chars - (unsigned int)font);
        *index_table = (VUCHARIDX *)((unsigned int)*index_table - (unsigned int)font);
        NuFileWrite(file, font, font->size);
        *chars = (VUCHAR *)((unsigned int)*chars + (unsigned int)font);
        *index_table = (VUCHARIDX *)((unsigned int)*index_table + (unsigned int)font);
        remaining = NuFileOpenSize(texture_file);
        while (remaining != 0) {
            size = NuFileRead(texture_file, buffer, remaining < 1024 ? remaining : 1024);
            NuFileWrite(file, buffer, size);
            remaining -= size;
        }
        NuFileClose(texture_file);
        NuFileClose(file);
    }
}

VUFNT *NuQFntDuplicate(VUFNT *font, int flags, int renderplane, VARIPTR *buffer, VARIPTR *end) {
    VUFNT *duplicate;
    if ((flags & NUQFNT_3D) == 0) {
        return font;
    }
    duplicate = (VUFNT *)((buffer->intaddr + 15) & ~15U);
    buffer->intaddr = (buffer->intaddr + 15) & ~15U;
    buffer->intaddr += font->size;
    if (buffer->intaddr < end->intaddr) {
        NuMemMove(duplicate, font, font->size);
        duplicate->flags |= 1;
        duplicate->chars = (VUCHAR *)((int)duplicate->chars + ((int)duplicate - (int)font));
        duplicate->index_table.a += (int)duplicate - (int)font;
    }
    duplicate->mtl = NuMtlCreate(1);
    duplicate->mtl->attrib = font->mtl->attrib;
    duplicate->mtl->attrib.unknown_54 = 0;
    duplicate->mtl->tid = font->mtl->tid;
    duplicate->mtl->sort_pri = font->mtl->sort_pri;
    duplicate->mtl->attrib.lighting = 2;
    if (flags & NUQFNT_Z_BUFFERED) {
        duplicate->mtl->attrib.zmode = 0;
    }
    NuMtlUpdate(duplicate->mtl);
    return duplicate;
}

NUQFNT *NuQFntLoadPtr(char *path, char *texture_path, int flags, int plane, VARIPTR *buffer, VARIPTR *end) {
    VARIPTR saved;
    int tid;
    char filename[1024];
    VUFNT_PC *platform;
    int size;
    VUFNT *font = NuQFntRead(path, buffer, *end);
    unsigned int address;
    if (font != NULL) {
        return font;
    }
    saved = *buffer;
    buffer->intaddr = (buffer->intaddr + 15) & ~15U;
    sprintf(filename, "%s.qfn", path);
    address = buffer->intaddr;
    size = NuFileLoadBuffer(filename, buffer->voidptr, end->intaddr - address);
    if (size != 0) {
        font = (VUFNT *)buffer->voidptr;
        font->chars = (VUCHAR *)((char *)font->chars + (int)font);
        font->index_table.a += (int)font;
        buffer->intaddr = (buffer->intaddr + size + 15) & ~15U;
        platform = (VUFNT_PC *)buffer->voidptr;
        font->psdata = platform;
        buffer->intaddr += sizeof(*platform);
        platform = font->psdata;
        font->scale_x = &platform->scale_x;
        font->scale_y = &platform->scale_y;
        font->abgr = &platform->abgr;
        if (texture_path == NULL) {
            sprintf(filename, "%s", path);
        } else {
            sprintf(filename, "%s", texture_path);
        }
        tid = NuTexRead(filename, buffer, *end);
        if (tid != 0) {
            font->mtl = NuMtlCreate(1);
            if (font->mtl != NULL) {
                font->mtl->diffuse.r = 1.0f;
                font->mtl->diffuse.g = 1.0f;
                font->mtl->diffuse.b = 1.0f;
                font->mtl->attrib.cull = 2;
                font->mtl->attrib.zmode = 3;
                font->mtl->alpha = 1.0f;
                font->mtl->attrib.alpha = 1;
                font->mtl->attrib.colour = 1;
                font->mtl->tid = (i16)tid;
                NuMtlUpdate(font->mtl);
                return font;
            }
            NuTexDestroy(tid);
        }
    }
    *buffer = saved;
    return NULL;
}

void NuQFntSet2d(VUFNT *font) {
    NuQFntPushPrintMode(NUQFNT_MODE_2D);
    NuQFntSet(font);
    NuQFntPopPrintMode();
}

void NuQFntSetScale2d(NUQFNT *font, float xs, float ys) {
    NuQFntPushPrintMode(NUQFNT_MODE_2D);
    NuQFntSetScale(font, xs, ys);
    NuQFntPopPrintMode();
}

void NuQFntSetColour2d(NUQFNT *font, unsigned int abgr) {
    NuQFntPushPrintMode(NUQFNT_MODE_2D);
    NuQFntSetColour(font, abgr);
    NuQFntPopPrintMode();
}

void NuQFntSetMtx2d(VUFNT *font, NUMTX *matrix) {
    NuQFntPushPrintMode(NUQFNT_MODE_2D);
    NuQFntSetMtx(font, matrix);
    NuQFntPopPrintMode();
}

void Unk_00571a10(void) {
}

void Unk_00571a20(void) {
}

u8 Unk_00571a30(void) {
    return 32;
}

u8 Unk_00571a40(void) {
    return 32;
}

void Unk_00571a50(void) {
}

void Unk_00571a60(void) {
}

void Unk_00571a70(void) {
}

i32 Unk_00571a80(void) {
    return 1;
}

i32 Unk_00571a90(void) {
    return 1;
}

i32 Unk_00571aa0(void) {
    return 1;
}

void Unk_00571ab0(void) {
}

void Unk_00571ac0(void) {
}

i32 Unk_00571ad0(void) {
    return 1;
}

void Unk_00571ae0(void) {
}

void Unk_00571af0(void) {
}

void Unk_00571b00(void) {
}

void Unk_00571b10(void) {
}

i32 Unk_00571b20(void) {
    return 1;
}

i32 Unk_00571b30(void) {
    return 1;
}

i32 Unk_00571b40(void) {
    return 1;
}

i32 Unk_00571b50(void) {
    return 1;
}

i32 Unk_00571b60(void) {
    return 1;
}

void Unk_00571b70(void) {
}

void Unk_00571b80(void) {
}

i32 Unk_00571b90(void) {
    return 0;
}

void Unk_00571ba0(void) {
}

void Unk_00571bb0(void) {
}

i32 Unk_00571bc0(void) {
    return 0;
}

void NuQFntPrintCharWHook(void *stream, NUQFNT *font, NUWCHAR *text, NUQFNT_PRINTMODE mode) {
    NuQFntPrintCharW(font, text, mode);
}

void NuQFntInit(VARIPTR *buffer, VARIPTR end) {
    static int initialised;
    if (!initialised) {
        VARIPTR font;
        VUFNT *result;
        initialised = 1;
        font.voidptr = sysfont;
        result = NuQFntReadBuffer(&font, buffer, end);
        system_qfont = result;
        if (result != NULL) {
            result->icgap = 1.0f;
            NuQFntSet(NULL);
        }
    }
}

void NuQFntSetPointSize(VUFNT *font, float width, float height) {
    unsigned short glyph_index;
    float scale_x;
    float scale_y;
    if (font == NULL) {
        font = system_qfont;
    }
    if (font == NULL) {
        return;
    }
    glyph_index = NuQFntEncodeUnicodeChar(font, 'M');
    if (glyph_index != 0xffff) {
        scale_x = (float)(width / font->chars[glyph_index].w * 7.0f);
        scale_y = (float)(height / font->height * 18.0f);
    } else {
        scale_y = (float)(height / font->height * 18.0f);
        scale_x = scale_y / height;
    }
    NuQFntSetScale(font, scale_x, scale_y);
    NuQFntSetScale2d(font, scale_x, scale_y);
}

void NuQFntMove(VUFNT *font, float x, float y, float z) {
    void *stream;
    if (font == NULL) {
        font = system_qfont;
    }
    if (font != NULL) {
        stream = (NuQFntMode & 2) != 0 ? NULL : (void *)&font->mtl->rs;
        NuQFntMoveRS(stream, font, x, y, z);
    }
}

void NuQFntPrintW(NUQFNT *font, NUWCHAR *text) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font != NULL) {
        NuQFntPrintCharW(font, text, NuQFntMode);
    }
}

void NuQFntPrintU(VUFNT *font, char *text) {
    unsigned short encoded[1024];
    if (font == NULL) {
        font = system_qfont;
    }
    if (font != NULL) {
        NuQFntUTF8toQCode(font, text, encoded);
        NuQFntPrintCharW(font, encoded, NuQFntMode);
    }
}

void NuQFntPrintV(VUFNT *font, const char *format, va_list arguments) {
    char text[1024];
    vsprintf(text, format, arguments);
    NuQFntPrintU(font, text);
}

void NuQFntPrintEx(VUFNT *font, int x, int y, int alignment, char *format, ...) {
    char text[1024];
    va_list arguments;
    int width;
    int left;

    NuQFntPushPrintMode(NUQFNT_MODE_2D);
    va_start(arguments, format);
    vsprintf(text, format, arguments);
    va_end(arguments);
    width = (int)NuQFntPrintLenU(font, text);
    switch (alignment) {
        case 0:
            left = x;
            break;
        case 1:
            left = x - width;
            break;
        case 2:
            left = x - width / 2;
            break;
        default:
            left = x;
            break;
    }
    NuQFntMove(font, (float)left, (float)y, 0.0f);
    NuQFntPrintU(font, text);
    NuQFntPopPrintMode();
}

void NuQFntMove2d(NUQFNT *font, float x, float y, float z) {
    NuQFntPushPrintMode(NUQFNT_MODE_2D);
    NuQFntMove(font, x, y, z);
    NuQFntPopPrintMode();
}

void NuQFntPrint2dW(VUFNT *font, unsigned short *text) {
    NuQFntPushPrintMode(NUQFNT_MODE_2D);
    NuQFntPrintW(font, text);
    NuQFntPopPrintMode();
}

void NuQFntPrint2dU(VUFNT *font, char *text) {
    NuQFntPushPrintMode(NUQFNT_MODE_2D);
    NuQFntPrintU(font, text);
    NuQFntPopPrintMode();
}

void NuQFntPrint3DW(VUFNT *font, unsigned short *text) {
    NuQFntPushPrintMode(NUQFNT_MODE_3D);
    NuQFntPrintW(font, text);
    NuQFntPopPrintMode();
}

void NuQFntPrint3DU(VUFNT *font, char *text) {
    NuQFntPushPrintMode(NUQFNT_MODE_3D);
    NuQFntPrintU(font, text);
    NuQFntPopPrintMode();
}

typedef struct font_stream_anchor_s {
    unsigned char prefix[4];
    unsigned char stream_anchor;
} FONT_STREAM_ANCHOR;

float NuQFntPrintJustifiedRSW(void *stream, VUFNT *font, unsigned short *text, float x, float y, float z, float sx, float sy, float width,
                              float line_spacing, unsigned int colour, NUMTX *matrix);

float NuQFntPrintJustifiedW(VUFNT *font, unsigned short *text, float x, float y, float z, float sx, float sy, float width,
                            float line_spacing, unsigned int colour, NUMTX *matrix) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font == NULL) {
        return 0.0f;
    }
    return NuQFntPrintJustifiedRSW(&((FONT_STREAM_ANCHOR *)font->mtl)->stream_anchor, font, text, x, y, z, sx, sy, width, line_spacing,
                                   colour, matrix);
}
