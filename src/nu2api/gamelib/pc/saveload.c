// from matohero src/nu2api/gamelib/pc/saveload.c
#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/gamelib/saveload.h"

/* Nothing in the game reads these. */
int g_unk0065d298 = -1;
int g_unk0065d29c = 1;
float g_unk0065d2a0[16] = {123456.0f, 123456.0f, 123456.0f, 123456.0f, 123456.0f, 123456.0f, 123456.0f, 123456.0f,
                           123456.0f, 123456.0f, 123456.0f, 123456.0f, 123456.0f, 123456.0f, 123456.0f, 123456.0f};
float g_unk0065d2e0[8] = {0.7265625f, 0.171875f, 0.75f, 0.20703125f, 0.75f, 0.171875f, 0.7734375f, 0.0087890625f};

char *slotfolder(int index);
char *fullslotname(int index);
char *fullcodename(int index);

int saveload_status;

int apisave_61716c = 2;
int apisave_617170 = 2048;
int apisave_617174 = 1;
int saveload_autosave = -1;

int saveload_savepresent;

int saveload_slotid;

int saveload_slotused[6];

unsigned int saveload_slotcode[6];

extern int g_unk0369cf5c;

/* Set by a load or save until the status is reset a second later (name as saga's). */
static int statuswait;

/* GetTickCount at the last load or save (name as saga's). */
static int savetimer;

/* The slot's file name: always savegame.bin, in the slot's folder (name as saga's). */
__inline char *slotname(int index) {
    static char slot_file[256];

    sprintf(slot_file, "savegame.bin", index);
    return slot_file;
}

char *slotfolder(int index) {
    static char name[256];
    char folder[256];

    FUN_0059ba90(name);
    sprintf(folder, "savegame_%d", index);
    strcat(name, "\\");
    strcat(name, folder);
    return name;
}

/* The unused buffers here and below give the functions the original's /GS cookie (any
 * local array over 4 bytes does, and an unused one takes no stack); perhaps they were
 * used by debug-only code. */
void createslotfolder(int slot) {
    static char name[256];
    char unused[256];

    strcpy(name, slotfolder(slot));
    NuFileCreateDir(name);
}

char *fullslotname(int index) {
    static char name[256];

    strcpy(name, slotfolder(index));
    strcat(name, "\\");
    strcat(name, slotname(index));
    return name;
}

char *fullcodename(int index) {
    static char name[256];

    strcpy(name, slotfolder(index));
    strcat(name, "\\");
    strcat(name, "code.bin");
    return name;
}

/* Rescans the slots: which have a code.bin, and their codes. Returns how many do. */
static int saveload_getinfo(void) {
    int i;
    int count;
    char *path;
    FILE *fp;
    unsigned int code;
    char unused[256];

    count = 0;
    saveload_savepresent = 0;
    for (i = 0; i < 6; i++) {
        saveload_slotused[i] = 0;
        saveload_slotcode[i] = 0;
        path = fullcodename(i);
        fp = fopen(path, "rb");
        if (fp != NULL) {
            fread(&code, 4, 1, fp);
            count++;
            saveload_slotused[i] = 1;
            saveload_slotcode[i] = code;
            saveload_savepresent = 1;
            fclose(fp);
        }
    }
    return count;
}

i32 Unk_0058a200(void) {
    return 0;
}

i32 Unk_0058a210(void) {
    return 1;
}

i32 Unk_0058a220(void) {
    return 1;
}

i32 Unk_0058a230(void) {
    return 1;
}

i32 Unk_0058a240(void) {
    return 1;
}

i32 Unk_0058a250(void) {
    return 1;
}

i32 Unk_0058a260(void) {
    return 1;
}

i32 Unk_0058a270(void) {
    return 0;
}

int saveloadCheckSlotsUsed(void) {
    int used = 0;
    int slot;
    char *name;
    FILE *file;
    for (slot = 0; slot < 6; ++slot) {
        name = fullslotname(slot);
        file = fopen(name, "rb");
        if (file != NULL) {
            ++used;
            fclose(file);
        }
    }
    return used;
}

i32 Unk_0058a380(void) {
    return 0;
}

i32 Unk_0058a390(void) {
    return 0;
}

int saveloadSaveSlot(int slot, void *buffer, int size) {
    char *path;
    FILE *fp;

    if (!saveload_slotused[slot]) {
        createslotfolder(slot);
    }
    path = fullslotname(slot);
    fp = fopen(path, "wb");
    fwrite(buffer, size, 1, fp);
    fclose(fp);
    return 1;
}

/* Opens the file for writing, so this empties it and reads nothing. */
int saveloadLoadSlot(int slot, void *buffer, int size) {
    char *path = fullslotname(slot);
    FILE *fp = fopen(path, "wb");

    fread(buffer, size, 1, fp);
    fclose(fp);
    return 1;
}

/* Deletes savegame.bin from the current directory, not the slot's folder. */
int saveloadDeleteSlot(int slot) {
    remove(slotname(slot));
    return 1;
}

void saveloadASLoad(int slotid, void *data, int size) {
    char *path;
    FILE *fp;
    char unused[256];

    saveload_status = 7;
    path = fullslotname(slotid);
    fp = fopen(path, "rb");
    fread(data, size, 1, fp);
    fclose(fp);
    statuswait = 1;
    savetimer = GetTickCount();
    saveload_slotid = slotid;
    saveload_autosave = slotid;
}

/* Rescans the slots and sets the status back to 1 a second after a load or save. */
void saveloadASCallEachFrame(void) {
    if (saveload_status == 0 && g_unk0369cf5c != 0) {
        saveload_getinfo();
        saveload_status = 1;
    }
    if (statuswait) {
        if ((int)GetTickCount() - savetimer > 1000) {
            statuswait = 0;
            saveload_getinfo();
            saveload_status = 1;
        }
    }
}

void Unk_0058a480(void) {
}

void saveloadASSave(int slotid, void *data, int size, unsigned int code) {
    char *path;
    FILE *fp;
    char unused[256];

    if (!saveload_slotused[slotid]) {
        createslotfolder(slotid);
    }
    statuswait = 1;
    savetimer = GetTickCount();
    saveload_status = 11;
    path = fullslotname(slotid);

    fp = fopen(path, "wb");
    fwrite(data, size, 1, fp);
    fclose(fp);
    path = fullcodename(slotid);
    fp = fopen(path, "wb");
    fwrite(&code, 4, 1, fp);
    fclose(fp);
    saveload_autosave = slotid;
    saveload_slotid = slotid;
}

/* Deletes savegame.bin from the current directory, not the slot's folder. */
void saveloadASDelete(int slotid) {
    remove(slotname(slotid));
    saveload_slotid = slotid;
    if (saveload_autosave == slotid) {
        saveload_autosave = -1;
    }
}

void saveloadInit(VARIPTR *buff, VARIPTR buffend, int maxsavegamesize, char *prodcode, char *iconname, char *unicodename,
                  unsigned short namelinefeedpos) {
    saveload_getinfo();
    saveload_status = 1;
    saveload_autosave = -1;
}

int saveloadAutoSave(void *buffer, int size, unsigned int hash) {
    if (saveload_autosave == -1 || saveload_autosave >= 6) {
        return 0;
    }
    saveloadASSave(saveload_autosave, buffer, size, hash);
    return 1;
}
