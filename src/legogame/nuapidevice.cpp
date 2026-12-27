#include "legoapi/screen.h"

extern "C" {
    void FUN_004c0660(void);

    /* The renderer calls these when it loses the device and has it back. */
    int NUAPIRestoreDeviceObjects(void) {
        FUN_004c0660();
        return 0;
    }

    int NUAPIReleaseDeviceObjects(void) {
        ReleasePauseRenderRT();
        return 0;
    }
}
