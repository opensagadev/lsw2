#ifndef NUCONFIG_H
#define NUCONFIG_H

typedef struct NUCONFIGSETTINGS_s {
    int v[24];
} NUCONFIGSETTINGS;

/* The settings nuconfig.txt holds after the bindings (name ours). */
typedef struct NUCONFIGOPTIONS_s {
    int v[19];
} NUCONFIGOPTIONS;

#ifdef __cplusplus
extern "C" {
#endif

    extern int PcInputMap[6][24];
    extern int PcInputDefaults[6][24];
    extern int NuConfigDevice;
    extern char *NuConfigDeviceNames[6];
    extern char *NuConfigKeyNames[0x139];
    extern char *NuConfigControlNames[24];
    extern char *NuConfigSettingNames[19];
    extern char NuConfigNewline[4];
    extern char *NuConfigUnboundName;
    extern NUCONFIGOPTIONS NuConfigSettings;
    extern int menu_6c978c;
    extern char *PcNoKeyName;
    extern char **PcPadKeyNames;
    extern char **PcMouseKeyNames;
    extern int *PcControlUsed;
    extern char PcButtonText[0x80];
    extern int PcInputMode;
    extern NUCONFIGSETTINGS *PcInputSrc1;
    extern NUCONFIGSETTINGS *PcInputSrc2;
    extern NUCONFIGSETTINGS PcInputCur1;
    extern NUCONFIGSETTINGS PcInputCur2;

    /* The pad/keyboard flag query (pcapi.cpp PCGetKeyFlag). */
    int PCGetKeyFlag(int index);
    /* Whether device `dev` has a control bound to a pad button. */
    int NuInputPadBound(int dev);
    char *GetButtonIconString(int button, char *a, char *b);
#ifdef __cplusplus
}
#endif

#endif
