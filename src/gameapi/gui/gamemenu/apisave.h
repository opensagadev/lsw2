#ifndef APISAVE_H
#define APISAVE_H

extern int SAVESLOTS;

extern int memcard_loadneeded;
extern int memcard_loadstarted;
extern int memcard_loadfailed;
extern int memcard_loadcorrupt;
extern int memcard_saveneeded;
extern int memcard_savestarted;
extern int memcard_savefailed;
extern int memcard_deleteneeded;
extern int memcard_deletestarted;
extern int memcard_deletefailed;
extern int memcard_formatme;
extern int memcard_formatting;
extern int memcard_formatfailed;
extern float memcard_loadmessage_delay;
extern float memcard_savemessage_delay;
extern float memcard_formatmessage_delay;
extern float memcard_deletemessage_delay;
extern float memcard_loadresult_delay;
extern float memcard_saveresult_delay;
extern float memcard_formatresult_delay;
extern float memcard_deleteresult_delay;
extern int memcard_autosave;
extern int memcard_justformatted;
extern float memcard_createmessage_delay;
extern float memcard_createresult_delay;
extern float memcard_message_delay;
extern float memcard_result_delay;

void SaveSystemInitialiseEx(int numslots, unsigned int (*hashfn)(void), void *data, int size, int autosave, void (*autosavefn)(void));
int TriggerAutoSave(void);
void loadsaveCallEachFrame(void);

#endif
