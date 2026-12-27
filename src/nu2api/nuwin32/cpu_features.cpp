// from saga-pc src/nu2api/nuwin32/cpu_features.cpp
#include "nu2api/nucore/nutypes.h"

/* What CpuDetectFeatures (not written: assembler) finds out about the processor. The CpuUnset ones it never sets. */
extern "C" {
    u32 CpuHas3dnow = 0;
    i32 PCClipUseSSE = 0;
    u32 CpuHasSse2 = 0;
    u32 CpuUnsetValue0 = 0;
    u32 CpuHasCpuid = 0;
    u32 CpuBasicLeafMax = 0;
    u32 CpuProcessorType = 0;
    u32 CpuFamily = 0;
    u32 CpuModel = 0;
    u32 CpuStepping = 0;
    u32 CpuUnsetValue1 = 0;
    u32 CpuHasFpu = 0;
    u32 CpuHasVme = 0;
    u32 CpuHasDe = 0;
    u32 CpuHasPse = 0;
    u32 CpuHasTsc = 0;
    u32 CpuHasMsr = 0;
    u32 CpuHasPae = 0;
    u32 CpuHasMce = 0;
    u32 CpuHasCmpxchg8b = 0;
    u32 CpuHasApic = 0;
    u32 CpuHasPge = 0;
    u32 CpuHasMca = 0;
    u32 CpuHasCmov = 0;
    u32 CpuHasPat = 0;
    u32 CpuHasMmx = 0;
    u32 CpuUnsetFeature0 = 0;
    u32 CpuUnsetFeature1 = 0;
    u32 CpuUnsetFeature2 = 0;
    u32 CpuUnsetFeature3 = 0;
    u32 CpuInitialized = 0;

    void CpuDetectFeatures(void);
}

extern "C" u32 CpuGetHasCpuid(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasCpuid;
}

extern "C" u32 CpuGetFamily(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuFamily;
}

extern "C" u32 CpuGetProcessorType(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuProcessorType;
}

extern "C" u32 CpuGetModel(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuModel;
}

extern "C" u32 CpuGetStepping(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuStepping;
}

extern "C" u32 CpuGetUnsetValue0(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuUnsetValue0;
}

extern "C" u32 CpuGetBasicLeafMax(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuBasicLeafMax;
}

extern "C" u32 CpuGetUnsetValue1(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuUnsetValue1;
}

extern "C" u32 CpuGetHasFpu(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasFpu;
}

extern "C" u32 CpuGetHasMmx(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasMmx;
}

extern "C" u32 CpuGetHasTsc(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasTsc;
}

extern "C" u32 CpuGetHasDe(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasDe;
}

extern "C" u32 CpuGetHasApic(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasApic;
}

extern "C" u32 CpuGetHasPat(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasPat;
}

extern "C" u32 CpuGetHasVme(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasVme;
}

extern "C" u32 CpuGetHasPse(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasPse;
}

extern "C" u32 CpuGetHasMsr(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasMsr;
}

extern "C" u32 CpuGetHasPae(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasPae;
}

extern "C" u32 CpuGetHasMce(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasMce;
}

extern "C" u32 CpuGetHasCmpxchg8b(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasCmpxchg8b;
}

extern "C" u32 CpuGetHasPge(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasPge;
}

extern "C" u32 CpuGetHasMca(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasMca;
}

extern "C" u32 CpuGetHasCmov(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasCmov;
}

extern "C" u32 CpuGetUnsetFeature0(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuUnsetFeature0;
}

extern "C" u32 CpuGetUnsetFeature1(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuUnsetFeature1;
}

extern "C" u32 CpuGetUnsetFeature2(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuUnsetFeature2;
}

extern "C" u32 CpuGetUnsetFeature3(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuUnsetFeature3;
}

extern "C" u32 CpuGetHas3dnow(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHas3dnow;
}

extern "C" i32 CpuGetHasSse(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return PCClipUseSSE;
}

extern "C" u32 CpuGetHasSse2(void) {
    if (CpuInitialized == 0) {
        CpuDetectFeatures();
        CpuInitialized = 1;
    }
    return CpuHasSse2;
}
