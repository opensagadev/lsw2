// from matohero src/gameapi/gui/gamemenu/apisave.c
#include "gameapi/gui/gamemenu/apisave.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/gamelib/saveload.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "nu2api/nucore/nutime.h"
#include "nu2api/nucore/folded.h"

/* Memory-card state shared with the menus (named by address until the rest of the save
 * code is decompiled). */
extern int apisave_6c9604;
extern int memcard_cardchanged;
extern int memcard_autosaveenabled;
extern int saveload_034b72a0;
extern int apisave_61716c;
extern int apisave_617174;
extern int apisave_6c9540;
extern int apisave_6c956c;
extern float apisave_6c9570;
extern float apisave_6c9574;
extern void (*apisave_6c95f4)(void);
extern int DAT_006c9578;
extern int memcard_autosavedisabled;
extern int MenuLoadOccurred;

void *SaveSlotPointer;

void *SaveSlotBackup;

int SaveSlotSize;

int memcard_autosave;

static unsigned int (*SaveHashFn)(void);

static int memcard_autosaveneeded;

int SAVESLOTS = 6;
int apisave_609eb4 = 50;
int apisave_609eb8 = 3;
int g_unk00651214 = 55;

void SaveSystemInitialiseEx(int numslots, unsigned int (*hashfn)(void), void *data, int size, int autosave, void (*autosavefn)(void)) {
    SAVESLOTS = numslots;
    if (numslots >= 6) {
        SAVESLOTS = 6;
    }
    SaveHashFn = hashfn;
    SaveSlotSize = size;
    SaveSlotPointer = data;
    SaveSlotBackup = NuMemAllocFn(size + 4, ".\\gui\\gamemenu\\apisave.c", 307);
    memcard_autosave = autosave;
    apisave_6c95f4 = autosavefn;
}

/* The sum of a save's data taken as ints, which the save is checked against. */
unsigned int ChecksumSaveData(void *data, int size) {
    unsigned int sum;
    int i;

    sum = 0;
    for (i = 0; i < size / 4; i++) {
        sum += ((int *)data)[i];
    }
    return sum;
}

void UpdateSaveSlots(void) {
    float frametime;
    unsigned int hash;

    frametime = NuTimeGetFrameTime();
    if (memcard_loadmessage_delay > 0.0f) {
        memcard_loadmessage_delay -= frametime;
    } else if (memcard_loadresult_delay > 0.0f) {
        memcard_loadresult_delay -= frametime;
    }
    if (memcard_savemessage_delay > 0.0f) {
        memcard_savemessage_delay -= frametime;
    } else if (memcard_saveresult_delay > 0.0f) {
        memcard_saveresult_delay -= frametime;
    }
    if (apisave_6c9570 > 0.0f) {
        apisave_6c9570 -= frametime;
    } else if (apisave_6c9574 > 0.0f) {
        apisave_6c9574 -= frametime;
        if (apisave_6c9574 <= 0.0f) {
            DAT_006c9578 = 0;
        }
    }
    if (memcard_formatmessage_delay > 0.0f) {
        memcard_formatmessage_delay -= frametime;
    } else if (memcard_formatresult_delay > 0.0f) {
        memcard_formatresult_delay -= frametime;
    }
    if (memcard_createmessage_delay > 0.0f) {
        memcard_createmessage_delay -= frametime;
    } else if (memcard_createresult_delay > 0.0f) {
        memcard_createresult_delay -= frametime;
    }
    if (memcard_deletemessage_delay > 0.0f) {
        memcard_deletemessage_delay -= frametime;
    } else if (memcard_deleteresult_delay > 0.0f) {
        memcard_deleteresult_delay -= frametime;
    }
    if (memcard_message_delay > 0.0f) {
        memcard_message_delay -= frametime;
    } else if (memcard_result_delay > 0.0f) {
        memcard_result_delay -= frametime;
    }
    if (apisave_61716c != 2) {
        memcard_justformatted = 0;
    }
    if (memcard_loadneeded != 0) {
        if (saveload_status == 1 && apisave_61716c == 2 && apisave_617174 != 0) {
            memcard_loadmessage_delay = 1.5f;
            if (SaveSlotBackup != NULL && SaveSlotSize != 0) {
                saveloadASLoad(apisave_6c9540, SaveSlotBackup, SaveSlotSize + 4);
                memcard_loadneeded = 0;
                memcard_loadcorrupt = 0;
                if (saveload_status != 1) {
                    memcard_loadstarted = 1;
                    memcard_loadfailed = 0;
                } else {
                    memcard_loadstarted = 0;
                    memcard_loadfailed = 1;
                }
            } else {
                memcard_loadfailed = 1;
                memcard_loadneeded = 0;
                memcard_loadstarted = 0;
                return;
            }
        }
    } else if (memcard_loadstarted != 0 && saveload_status == 1) {
        memcard_loadstarted = 0;
        if (saveload_error == 0) {
            if (ChecksumSaveData(SaveSlotBackup, SaveSlotSize) != *(unsigned int *)((char *)SaveSlotBackup + SaveSlotSize)) {
                memcard_loadcorrupt = 1;
                saveload_autosave = -1;
            } else {
                NuMemMove(SaveSlotPointer, SaveSlotBackup, SaveSlotSize);
                MenuLoadOccurred = 1;
            }
        } else {
            saveload_autosave = -1;
            memcard_loadfailed = 1;
        }
    }
    if (memcard_autosaveneeded != 0) {
        memcard_autosaveneeded = 0;
        if (saveload_autosave != -1) {
            apisave_6c956c = 1;
            DAT_006c9578 = 1;
            apisave_6c9570 = 1.5f;
        }
    } else if (apisave_6c956c != 0) {
        if (memcard_saveneeded == 0) {
            if (memcard_savestarted == 0) {
                if (apisave_6c9570 <= 0.0f) {
                    apisave_6c9540 = saveload_autosave;
                    memcard_saveneeded = 1;
                }
            }
        }
    }
    if (memcard_saveneeded != 0) {
        if (saveload_status == 1 && apisave_61716c == 2 && apisave_617174 != 0) {
            memcard_savemessage_delay = 1.5f;
            if (SaveSlotBackup != NULL && SaveSlotSize != 0) {
                if (SaveHashFn != NULL) {
                    hash = SaveHashFn();
                } else {
                    hash = -1;
                }
                if (apisave_6c9540 != -1) {
                    NuMemMove(SaveSlotBackup, SaveSlotPointer, SaveSlotSize);
                    *(unsigned int *)((char *)SaveSlotBackup + SaveSlotSize) = ChecksumSaveData(SaveSlotBackup, SaveSlotSize);
                    saveloadASSave(apisave_6c9540, SaveSlotBackup, SaveSlotSize + 4, hash);
                }
                memcard_saveneeded = 0;
                if (saveload_status != 1) {
                    memcard_savestarted = 1;
                    memcard_savefailed = 0;
                } else {
                    memcard_savestarted = 0;
                    memcard_savefailed = 1;
                    if (saveload_autosave != -1) {
                        saveload_saveinprogress = 1;
                        saveload_autosave = -1;
                    }
                }
                memcard_justformatted = 0;
            } else {
                memcard_savefailed = 1;
                memcard_saveneeded = 0;
                memcard_savestarted = 0;
                return;
            }
        }
    } else if (memcard_savestarted != 0) {
        if (saveload_status == 1) {
            memcard_savestarted = 0;
            if (saveload_error != 0) {
                memcard_savefailed = 1;
                if (saveload_autosave != -1) {
                    saveload_saveinprogress = 1;
                    saveload_autosave = -1;
                }
                DAT_006c9578 = 0;
                apisave_6c956c = 0;
            } else if (apisave_6c956c != 0) {
                apisave_6c9574 = 1.5f;
                apisave_6c956c = 0;
            }
        }
    }
    if (memcard_deleteneeded != 0) {
        if (saveload_status == 1 && apisave_61716c == 2 && apisave_617174 != 0) {
            saveloadASDelete(apisave_6c9540);
            memcard_deleteneeded = 0;
            memcard_deletestarted = 1;
            memcard_deletemessage_delay = 1.5f;
            memcard_deletefailed = 1;
        }
    } else if (memcard_deletestarted != 0 && saveload_status == 1) {
        memcard_deletestarted = 0;
        memcard_deletefailed = 0;
        if (saveload_error != 0) {
            memcard_deletefailed = 1;
        }
    }
    if (memcard_formatme != 0) {
        if (saveload_status == 1 && apisave_61716c == 2) {
            FUN_0058a480();
            memcard_formatme = 0;
            memcard_formatting = 1;
            memcard_formatfailed = 0;
            memcard_formatmessage_delay = 1.5f;
            memcard_justformatted = 0;
        }
    } else if (memcard_formatting != 0 && saveload_status == 3) {
        memcard_formatting = 0;
        if (saveload_error == 0) {
            memcard_justformatted = 1;
        } else {
            memcard_formatfailed = 1;
        }
    }
    if (saveload_saveinprogress != 0) {
        if (apisave_6c956c != 0) {
            memcard_saveresult_delay = 1.5f;
            memcard_savefailed = 1;
        }
        apisave_6c956c = 0;
        DAT_006c9578 = 0;
        memcard_autosaveneeded = 0;
        apisave_6c9570 = 0.0f;
        apisave_6c9574 = 0.0f;
        memcard_autosavedisabled = 1;
    }
}

int TriggerAutoSave(void) {
    if (memcard_autosave != 0 && memcard_autosaveenabled != 0 && saveload_autosave != -1) {
        memcard_autosaveneeded = 1;
        return 1;
    }
    return 0;
}

void loadsaveCallEachFrame(void) {
    int i;
    int n;

    saveloadASCallEachFrame();
    if (saveload_034b72a0 != 0) {
        memcard_cardchanged = 1;
    }
    UpdateSaveSlots();
    n = 0;
    apisave_6c9604 = 0;
    if (saveload_savepresent != 0) {
        i = 0;
        if (SAVESLOTS > 0) {
            do {
                if (saveload_slotused[i] != 0) {
                    n++;
                }
                i++;
            } while (i < SAVESLOTS);
            apisave_6c9604 = n;
        }
    }
}
