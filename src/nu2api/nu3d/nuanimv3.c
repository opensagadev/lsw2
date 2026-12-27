// from matohero src/nu2api/nu3d/nuanimv3.c
#include "nu2api/nu3d/nuanimbuffer.h"
#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/numem.h"

/* Holds every animation on its last frame (a debug switch). */
char ForcePlayEndFrame;

/* Bytes per key block for keyed curve types 0-15; types 16 and up are constants. */
const unsigned char KeyStructSizes[16] = {3, 4, 4, 3, 4, 3, 4, 8, 4, 0, 0, 0, 0, 0, 0, 0};

/* 'ANI4'/'ANI5' data starts with an ANI3_ANIMHEADER; older NUANIMDATA2 keeps the counts
 * in its own fields. */
int NuAnimNumNodes(NUANIMDATA2 *Anim) {
    if (*(int *)&Anim->_endframe >= 'ANI4' && *(int *)&Anim->_endframe <= 'ANI5') {
        return ((ANI3_ANIMHEADER *)Anim)->NumNodes;
    }
    return Anim->_nnodes;
}

void NuAnimSetNumNodes(NUANIMDATA2 *Anim, int NumNodes) {
    if (*(int *)&Anim->_endframe >= 'ANI4' && *(int *)&Anim->_endframe <= 'ANI5') {
        ((ANI3_ANIMHEADER *)Anim)->NumNodes = NumNodes;
    } else {
        Anim->_nnodes = NumNodes;
    }
}

float NuAnimEndFrame(NUANIMDATA2 *Anim) {
    if (*(int *)&Anim->_endframe >= 'ANI4' && *(int *)&Anim->_endframe <= 'ANI5') {
        return (float)((ANI3_ANIMHEADER *)Anim)->OriginalNumFrames + (float)((ANI3_ANIMHEADER *)Anim)->FirstFrame;
    }
    return Anim->_endframe;
}

float NuAnimEndFrameOld(NUANIMDATA *Anim) {
    if (*(int *)&Anim->time >= 'ANI4' && *(int *)&Anim->time <= 'ANI5') {
        return (float)((ANI3_ANIMHEADER *)Anim)->OriginalNumFrames + (float)((ANI3_ANIMHEADER *)Anim)->FirstFrame;
    }
    return Anim->time;
}

unsigned int ANI_GetKey16(unsigned char *Keys) {
    /* Reads only the first byte. */
    return Keys[0];
}

/* Splits a packed key block of 3 or 4 bytes into its value and the blends above it. */
void ANI_GetKeyParts2(int KeyType, unsigned char *Keys, unsigned int *Value, unsigned int *Blend) {
    unsigned int Bits;

    switch (KeyType) {
        case 0:
            Bits = Keys[0] + (Keys[1] << 8) + (Keys[2] << 16);
            *Value = Bits & 0x7f;
            *Blend = Bits >> 7;
            break;
        case 1:
            Bits = Keys[0] + (Keys[1] << 8) + (Keys[2] << 16) + (Keys[3] << 24);
            *Value = Bits & 0x3ff;
            *Blend = Bits >> 10;
            break;
    }
}

/* Digit ISubKey of four blends of 0-18 packed in base 19. */
float ANI_GetBlend2(int KeyType, unsigned int IBlend, int ISubKey) {
    switch (ISubKey) {
        case 0:
            IBlend = IBlend / 6859;
            return IBlend * 0.05555556f;
        case 1:
            IBlend = (IBlend / 361) % 19;
            return IBlend * 0.05555556f;
        case 2:
            IBlend = (IBlend / 19) % 19;
            return IBlend * 0.05555556f;
        default:
            IBlend = IBlend % 19;
            return IBlend * 0.05555556f;
    }
}

/* The same for key type 0, and in base 45 for key type 1. */
float ANI_GetBlend3(int KeyType, unsigned int IBlend, int ISubKey) {
    switch (KeyType) {
        case 0:
            switch (ISubKey) {
                case 0:
                    IBlend = IBlend / 6859;
                    break;
                case 1:
                    IBlend = (IBlend / 361) % 19;
                    break;
                case 2:
                    IBlend = (IBlend / 19) % 19;
                    break;
                case 3:
                    IBlend = IBlend % 19;
                    break;
            }
            return IBlend * (1.0f / 18.0f);
        case 1:
            switch (ISubKey) {
                case 0:
                    IBlend = IBlend / 91125;
                    break;
                case 1:
                    IBlend = (IBlend / 2025) % 45;
                    break;
                case 2:
                    IBlend = (IBlend / 45) % 45;
                    break;
                case 3:
                    IBlend = IBlend % 45;
                    break;
            }
            return IBlend * (1.0f / 44.0f);
    }
    return 0.0f;
}

/* Splits a 32-bit key block: returns the 8-bit value, stores the four 6-bit blends. */
static unsigned int FUN_0055ddc0(unsigned int *Keys, unsigned int *Blend) {
    unsigned int Bits;

    Bits = *Keys;
    *Blend = Bits >> 8;
    return Bits & 0xff;
}

static float FUN_0055ddd0(unsigned int IBlend, int ISubKey) {
    float Blend;
    Blend = ((IBlend >> (ISubKey * 6)) & 0x3f) * 0.0158730205f;
    return Blend;
}

/* A value from a block of 16-bit keys with 12-bit blends packed in their top bits:
 * sub-key ISubKey interpolates between this block's key and the next (CurveSize bytes
 * on), scaled into the curve's range. */
float CalcValue1648(char *Keys, int ISubKey, int CurveSize, float FrameFrac, ANI3_SCALEMIN *CurveScalesMins) {
    unsigned short *K0;
    unsigned short *K1;
    float Value;
    float Blend;
    float Blend2;
    int Blend0;
    int Blend1;

    K0 = (unsigned short *)Keys;
    K1 = (unsigned short *)(Keys + CurveSize);
    Value = 0.0f;
    switch (ISubKey) {
        case 0:
            Blend0 = K0[1] & 0xfff;
            Blend1 = K0[2] & 0xfff;
            Blend = (Blend1 - Blend0) * FrameFrac + Blend0;
            Value = (K1[0] - K0[0]) * (Blend * (1.0f / 4095.0f)) + K0[0];
            Value = Value * CurveScalesMins->Scale + CurveScalesMins->Min;
            break;
        case 1:
            Blend0 = K0[2] & 0xfff;
            Blend1 = K0[3] & 0xfff;
            Blend = (Blend1 - Blend0) * FrameFrac + Blend0;
            Value = (K1[0] - K0[0]) * (Blend * (1.0f / 4095.0f)) + K0[0];
            Value = Value * CurveScalesMins->Scale + CurveScalesMins->Min;
            break;
        case 2:
            Blend0 = K0[3] & 0xfff;
            Blend1 = (K0[1] >> 12) | ((K0[2] & 0xf000) >> 8) | ((K0[3] & 0xf000) >> 4);
            Blend = (Blend1 - Blend0) * FrameFrac + Blend0;
            Value = (K1[0] - K0[0]) * (Blend * (1.0f / 4095.0f)) + K0[0];
            Value = Value * CurveScalesMins->Scale + CurveScalesMins->Min;
            break;
        case 3:
            Blend0 = (unsigned short)((K0[1] >> 12) | ((K0[2] & 0xf000) >> 8) | ((K0[3] & 0xf000) >> 4));
            Blend1 = K1[1] & 0xfff;
            Blend = (float)Blend0 * (K1[0] - K0[0]) * (1.0f / 4095.0f) + K0[0];
            Blend2 = (float)(((unsigned short *)(Keys + CurveSize * 2))[0] - K1[0]) * Blend1 * (1.0f / 4095.0f) + K1[0];
            Value = (Blend2 - Blend) * FrameFrac + Blend;
            Value = Value * CurveScalesMins->Scale + CurveScalesMins->Min;
            break;
    }
    return Value;
}

/* Which curve set flag bits say a joint has translation, rotation and scale curves. */
static unsigned char CurveSetMask[3] = {2, 1, 8};

/* Decodes one curve of a joint at the current key block into *dst: a 6-bit blended pair of
 * 8-bit keys, or a constant. */
#define V4_JOINT_KEY6(dst)                                                                                                                 \
    IValue0 = FUN_0055ddc0((unsigned int *)Keys, &IBlend0);                                                                                \
    IValue1 = FUN_0055ddc0((unsigned int *)(Keys + CurveSize), &IBlend1);                                                                  \
    Blend = FUN_0055ddd0(IBlend0, ISubKey);                                                                                                \
    if (ISubKey < 3) {                                                                                                                     \
        Value0 = (float)IValue0;                                                                                                           \
        *(dst) = (((float)IValue1 - Value0) * ((FUN_0055ddd0(IBlend0, ISubKey + 1) - Blend) * FrameFrac + Blend) + Value0) *               \
                     CurveScalesMins->Scale +                                                                                              \
                 CurveScalesMins->Min;                                                                                                     \
    } else {                                                                                                                               \
        Value1 = (float)IValue1;                                                                                                           \
        Value0 = (float)IValue0;                                                                                                           \
        Value0 = (Value1 - Value0) * Blend + Value0;                                                                                       \
        IValue2 = FUN_0055ddc0((unsigned int *)(Keys + CurveSize * 2), &IBlend2);                                                          \
        *(dst) =                                                                                                                           \
            (((((float)IValue2 - Value1) * FUN_0055ddd0(IBlend1, 0) + Value1) - Value0) * FrameFrac + Value0) * CurveScalesMins->Scale +   \
            CurveScalesMins->Min;                                                                                                          \
    }                                                                                                                                      \
    Keys += 4;                                                                                                                             \
    CurveScalesMins++;

#define V4_JOINT_CURVE(dst, kt)                                                                                                            \
    if ((kt) == 6) {                                                                                                                       \
        V4_JOINT_KEY6(dst)                                                                                                                 \
    } else {                                                                                                                               \
        *(dst) = Constants[kt] * AHdr->ConstantScale + AHdr->ConstantBase;                                                                 \
    }

/* The same with the constant first (ANI_SimpleAni3PlayerV4Joint). */
#define V4_JOINT_CURVE_C(dst, kt)                                                                                                          \
    if ((kt) != 6) {                                                                                                                       \
        *(dst) = Constants[kt] * AHdr->ConstantScale + AHdr->ConstantBase;                                                                 \
    } else {                                                                                                                               \
        V4_JOINT_KEY6(dst)                                                                                                                 \
    }

/* Evaluates every curve of node NodeNum at Frame into Results (CurveFilter, if given,
 * lists the curves wanted in order). Frame is mapped onto the stored frames; keys come
 * in blocks of four frames (CurveSize bytes per block), and each curve's key type picks
 * its decoder: 6 is an 8-bit value with 6-bit blends, 7 CalcValue1648's 16-bit values,
 * 8 an index into the short array, and 16 and up a constant. */
void ANI_Ani3ExtractAllNodeCurves(ANI3_ANIMHEADER *AHdr, float Frame, float *Results, int NodeNum, signed char *CurveFilter) {
    int IFrame;
    int ISubKey;
    int IKeyBlock;
    float FrameFrac;
    unsigned short *KeyTypes;
    unsigned char *Keys;
    unsigned short *Constants;
    short *ShortArray;
    unsigned char *CurveFlags;
    ANI3_SCALEMIN *CurveScalesMins;
    unsigned int CurveSize;
    unsigned short KeyType;
    int NumCurves;
    int a;
    int b;

    NumCurves = AHdr->NumCurves;
    if (ForcePlayEndFrame && AHdr->EndFrames) {
        Frame = AHdr->NumFrames + AHdr->EndFrames - 4;
    } else if (AHdr->NumFrames == 1) {
        Frame = 0.0f;
    } else {
        Frame = (Frame - AHdr->FirstFrame) * (AHdr->NumFrames - 1) / (AHdr->OriginalNumFrames - 1);
        if (Frame < 0.0f) {
            Frame = 0.0f;
        }
        if (Frame >= AHdr->NumFrames - 1) {
            Frame = AHdr->NumFrames - 1;
        }
    }
    IFrame = Frame;
    FrameFrac = Frame - IFrame;
    ISubKey = IFrame & 3;
    CurveSize = AHdr->CurveGroupSize;
    CurveFlags = (unsigned char *)(ANI3_PTR(AHdr, KeyTypes, unsigned short *) + AHdr->NumNodes * NumCurves);
    KeyTypes = ANI3_PTR(AHdr, KeyTypes, unsigned short *);
    CurveScalesMins = ANI3_PTR(AHdr, CurveScalesMins, ANI3_SCALEMIN *);
    Constants = ANI3_PTR(AHdr, Constants, unsigned short *);
    ShortArray = (short *)Constants;
    Constants = Constants + AHdr->NumShortIntegers - 16;
    IKeyBlock = IFrame / 4;
    Keys = (unsigned char *)ANI3_PTR(AHdr, Keys, void *) + IKeyBlock * CurveSize;
    for (a = 0; a < NodeNum; a++) {
        CurveFlags += NumCurves;
        for (b = 0; b < NumCurves; b++) {
            KeyType = *KeyTypes++;
            if (KeyType < 16) {
                Keys += KeyStructSizes[KeyType];
                CurveScalesMins++;
            }
        }
    }
    for (b = 0; b < NumCurves; b++, Results++, CurveFlags++) {
        unsigned int IValue0;
        unsigned int IValue1;
        unsigned int IBlend0;
        unsigned int IBlend1;
        unsigned int IBlend2;
        unsigned int IValue2;
        float Value0;
        float Value1;
        float Blend;
        float FF;

        KeyType = *KeyTypes++;
        if (CurveFilter != NULL) {
            if (b != *CurveFilter) {
                switch (KeyType) {
                    case 6:
                        Keys += 4;
                        CurveScalesMins++;
                        break;
                    case 7:
                        Keys += 8;
                        CurveScalesMins++;
                        break;
                    case 8:
                        Keys += 4;
                        break;
                }
                continue;
            }
            CurveFilter++;
        }
        if (*CurveFlags & 1) {
            FF = 0.0f;
        } else {
            FF = FrameFrac;
        }
        switch (KeyType) {
            case 6:
                IValue0 = FUN_0055ddc0((unsigned int *)Keys, &IBlend0);
                IValue1 = FUN_0055ddc0((unsigned int *)(Keys + CurveSize), &IBlend1);
                Blend = FUN_0055ddd0(IBlend0, ISubKey);
                if (ISubKey < 3) {
                    Value0 = (float)IValue0;
                    *Results = (((float)IValue1 - Value0) * ((FUN_0055ddd0(IBlend0, ISubKey + 1) - Blend) * FF + Blend) + Value0) *
                                   CurveScalesMins->Scale +
                               CurveScalesMins->Min;
                } else {
                    Value1 = (float)IValue1;
                    Value0 = (float)IValue0;
                    Value0 = (Value1 - Value0) * Blend + Value0;
                    IValue2 = FUN_0055ddc0((unsigned int *)(Keys + CurveSize * 2), &IBlend2);
                    *Results = (((((float)IValue2 - Value1) * FUN_0055ddd0(IBlend1, 0) + Value1) - Value0) * FF + Value0) *
                                   CurveScalesMins->Scale +
                               CurveScalesMins->Min;
                }
                Keys += 4;
                CurveScalesMins++;
                break;
            case 7:
                *Results = CalcValue1648((char *)Keys, ISubKey, CurveSize, FF, CurveScalesMins);
                Keys += 8;
                CurveScalesMins++;
                break;
            case 8:
                *Results = ShortArray[Keys[ISubKey]];
                Keys += 4;
                break;
            default:
                *Results = Constants[KeyType] * AHdr->ConstantScale + AHdr->ConstantBase;
                break;
        }
    }
}

/* Plays an animation's joints (StartJoint on, NumJoints of them) at Frame into AnimBuf: for
 * each joint with translation, rotation or scale curves, its three curves of each. */
int ANI_SimpleAni3PlayerV4Joint(ANI3_ANIMHEADER *AHdr, float Frame, NUANIMBUFF *AnimBuf, int NumJoints, int StartJoint) {
    int ISubKey;
    unsigned char *curvesetflagsEND;
    int IFrame;
    float FrameFrac;
    float *Results;
    unsigned short *KeyTypes;
    unsigned char *Keys;
    unsigned short *Constants;
    ANI3_SCALEMIN *CurveScalesMins;
    unsigned int CurveSize;
    int TriXYZ;
    unsigned char *curvesetflags;
    char *DestCurveSetFlags;
    unsigned char CurveSetFlag;
    unsigned short KeyType;
    unsigned short KT;
    int K;
    int NJ;
    unsigned int IValue0;
    unsigned int IValue1;
    unsigned int IBlend0;
    unsigned int IBlend1;
    unsigned int IBlend2;
    unsigned int IValue2;
    float Value0;
    float Blend;
    float Value1;

    curvesetflags = ANI3_PTR(AHdr, curvesetflags, unsigned char *);
    if (AHdr->NumFrames == 1) {
        Frame = 0.0f;
    } else {
        Frame = (Frame - AHdr->FirstFrame) * (AHdr->NumFrames - 1) / (AHdr->OriginalNumFrames - 1);
        if (Frame < 0.0f) {
            Frame = 0.0f;
        }
        if (Frame >= AHdr->NumFrames - 1) {
            Frame = AHdr->NumFrames - 1;
        }
    }
    Results = (float *)AnimBuf->joints;
    IFrame = Frame;
    CurveSize = AHdr->CurveGroupSize;
    KeyTypes = ANI3_PTR(AHdr, KeyTypes, unsigned short *);
    CurveScalesMins = ANI3_PTR(AHdr, CurveScalesMins, ANI3_SCALEMIN *);
    Constants = ANI3_PTR(AHdr, Constants, unsigned short *) - 16;
    FrameFrac = Frame - IFrame;
    ISubKey = IFrame & 3;
    Keys = (unsigned char *)ANI3_PTR(AHdr, Keys, void *) + IFrame / 4 * CurveSize;
    NJ = NumJoints;
    if (AHdr->NumNodes < NJ) {
        NJ = AHdr->NumNodes;
    }
    curvesetflagsEND = curvesetflags + StartJoint;
    DestCurveSetFlags = AnimBuf->CurveSetFlags + StartJoint;
    for (; curvesetflags < curvesetflagsEND; curvesetflags++) {
        TriXYZ = 0;
        CurveSetFlag = *curvesetflags;
        do {
            if ((CurveSetMask[TriXYZ] & CurveSetFlag) == 0) {
                Results += 3;
                KeyTypes += 3;
            } else {
                KeyType = *KeyTypes++;
                if (KeyType < 16) {
                    Keys += 4;
                    CurveScalesMins++;
                }
                KeyType = *KeyTypes++;
                if (KeyType < 16) {
                    Keys += 4;
                    CurveScalesMins++;
                }
                KeyType = *KeyTypes++;
                if (KeyType < 16) {
                    Keys += 4;
                    CurveScalesMins++;
                }
                Results += 3;
            }
            TriXYZ++;
        } while (TriXYZ < 3);
    }
    curvesetflagsEND += NJ;
    for (; curvesetflags < curvesetflagsEND; curvesetflags++) {
        CurveSetFlag = *curvesetflags;
        *DestCurveSetFlags = CurveSetFlag;
        DestCurveSetFlags++;
        for (TriXYZ = 0; TriXYZ < 3; TriXYZ++) {
            if ((CurveSetMask[TriXYZ] & CurveSetFlag) == 0) {
                if (TriXYZ != 2) {
                    Results[2] = 0.0f;
                    Results[1] = 0.0f;
                    Results[0] = 0.0f;
                } else {
                    Results[2] = 1.0f;
                    Results[1] = 1.0f;
                    Results[0] = 1.0f;
                }
                Results = Results + 3;
                KeyTypes += 3;
            } else {
                KT = *KeyTypes++;
                K = KT;
                V4_JOINT_CURVE_C(Results, K)
                Results++;
                KT = *KeyTypes++;
                K = KT;
                V4_JOINT_CURVE_C(Results, K)
                Results++;
                KT = *KeyTypes++;
                K = KT;
                V4_JOINT_CURVE_C(Results, K)
                Results++;
            }
        }
    }
    return 0;
}

/* Turns the three angles by half a turn, y the other way round. */
void ANI_RadToAltRad(NUVEC *In, NUVEC *Out) {
    Out->x = In->x + 3.1415927f;
    if (Out->x > 3.1415927f) {
        Out->x -= 6.2831855f;
    }
    Out->y = -(In->y + 3.1415927f);
    if (Out->y < -3.1415927f) {
        Out->y += 6.2831855f;
    }
    Out->z = In->z + 3.1415927f;
    if (Out->z > 3.1415927f) {
        Out->z -= 6.2831855f;
    }
}

float TruncateRad(float r) {
    if (r < -3.1415927f) {
        return (unsigned short)(int)(r * -20860.756f) * (-3.1415927f / 65536.0f);
    }
    if (r > 3.1415927f) {
        return (unsigned short)(int)(r * 20860.756f) * (3.1415927f / 65536.0f);
    }
    return r;
}

/* Blends an animation's joints into AnimBuf: each curve moves the value already there by
 * ABlend of the way to the new one (rotations the short way round), scales and missing
 * curves too. Trans1, if given and StartJoint is 0, gets the first joint's translation
 * (with z negated). Like ANI_SimpleAni3PlayerV4Joint otherwise. */
int ANI_SimpleAni3PlayerV4Joint_Blend(ANI3_ANIMHEADER *AHdr, float Frame, NUANIMBUFF *AnimBuf, float ABlend, int NumJoints, int StartJoint,
                                      NUVEC *Trans1) {
    float FrameFrac;
    float Dif;
    char *DestCurveSetFlags;
    int IFrame;
    int ISubKey;
    float *Results;
    unsigned short *KeyTypes;
    unsigned char *Keys;
    unsigned short *Constants;
    unsigned int CurveSize;
    ANI3_SCALEMIN *CurveScalesMins;
    int TriXYZ;
    int j;
    unsigned char *curvesetflags;
    unsigned char *curvesetflagsEND;
    char CurveSetFlag;
    unsigned int KeyType;
    unsigned int IValue1;
    unsigned int IValue0;
    unsigned int IBlend0;
    unsigned int IBlend1;
    unsigned int IBlend2;
    unsigned int IValue2;
    float Value0;
    float Value1;
    float Blend;
    float Result;
    float InvBlend;

    InvBlend = 1.0f - ABlend;
    curvesetflags = ANI3_PTR(AHdr, curvesetflags, unsigned char *);
    Frame = (Frame - AHdr->FirstFrame) * (AHdr->NumFrames - 1) / (AHdr->OriginalNumFrames - 1);
    if (Frame < 0.0f) {
        Frame = 0.0f;
    }
    if (Frame >= AHdr->NumFrames) {
        Frame = AHdr->NumFrames - 1;
    }
    Results = (float *)AnimBuf->joints;
    IFrame = Frame;
    CurveScalesMins = ANI3_PTR(AHdr, CurveScalesMins, ANI3_SCALEMIN *);
    Constants = ANI3_PTR(AHdr, Constants, unsigned short *) - 16;
    FrameFrac = Frame - IFrame;
    KeyTypes = ANI3_PTR(AHdr, KeyTypes, unsigned short *);
    ISubKey = IFrame & 3;
    CurveSize = AHdr->CurveGroupSize;
    Keys = (unsigned char *)ANI3_PTR(AHdr, Keys, void *) + IFrame / 4 * CurveSize;
    if (AHdr->NumNodes < NumJoints) {
        NumJoints = AHdr->NumNodes;
    }
    curvesetflagsEND = curvesetflags + StartJoint;
    DestCurveSetFlags = AnimBuf->CurveSetFlags + StartJoint;
    if (StartJoint != 0) {
        Trans1 = NULL;
    }
    for (; curvesetflagsEND > curvesetflags; curvesetflags++) {
        TriXYZ = 0;
        do {
            if ((CurveSetMask[TriXYZ] & *curvesetflags) == 0) {
                Results = Results + 3;
                KeyTypes += 3;
            } else {
                KeyType = *KeyTypes++;
                if (KeyType < 16) {
                    Keys += KeyStructSizes[KeyType];
                    CurveScalesMins++;
                }
                KeyType = *KeyTypes++;
                if (KeyType < 16) {
                    Keys += KeyStructSizes[KeyType];
                    CurveScalesMins++;
                }
                KeyType = *KeyTypes++;
                if (KeyType < 16) {
                    Keys += KeyStructSizes[KeyType];
                    CurveScalesMins++;
                }
                Results += 3;
            }
            TriXYZ++;
        } while (3 > TriXYZ);
    }
    curvesetflagsEND += NumJoints;
    for (; curvesetflags < curvesetflagsEND; curvesetflags++) {
        CurveSetFlag = *curvesetflags;
        *DestCurveSetFlags |= CurveSetFlag;
        DestCurveSetFlags++;
        for (TriXYZ = 0; 3 > TriXYZ; TriXYZ++) {
            if ((CurveSetMask[TriXYZ] & CurveSetFlag) == 0) {
                if (TriXYZ != 2) {
                    Results[0] = Results[0] * InvBlend;
                    Results[1] = InvBlend * Results[1];
                    Results[2] = InvBlend * Results[2];
                    if (Trans1 != NULL) {
                        Trans1->z = 0.0f;
                        Trans1->y = 0.0f;
                        Trans1->x = 0.0f;
                        Trans1 = NULL;
                        Results += 3;
                        KeyTypes += 3;
                        continue;
                    }
                } else {
                    Results[0] = ABlend + InvBlend * Results[0];
                    Results[1] = InvBlend * Results[1] + ABlend;
                    Results[2] = ABlend + Results[2] * InvBlend;
                }
            } else {
                for (j = 0; j < 3; j++) {
                    V4_JOINT_CURVE_C((&Result), *KeyTypes)
                    KeyTypes++;
                    Dif = Result - *Results;
                    if (TriXYZ == 1 && (Dif > 3.14159274f || Dif < -3.14159274f)) {
                        int v;

                        v = (int)(10430.3779f * Dif) & 0xffff;
                        if (v >= 0x8000) {
                            v -= 0x10000;
                        }
                        Dif = v * 9.58738019e-05f;
                    }
                    if (Trans1 != NULL) {
                        if (j == 0) {
                            Trans1->x = Result;
                        } else if (j == 1) {
                            Trans1->y = Result;
                        } else {
                            Trans1->z = -Result;
                            Trans1 = NULL;
                        }
                    }
                    *Results += Dif * ABlend;
                    Results++;
                }
                continue;
            }
            Results = Results + 3;
            KeyTypes += 3;
        }
    }
    return 0;
}

/* Relocates an 'ANI4' header's arrays by Offset. An 'ANI3' file is a NUANIMDATAHDR
 * over NUANIMDATA2: its data moves by where it was saved, and the curve pointer is
 * advanced in curves rather than bytes. */
void ANI_FixUpAddrs(ANI3_ANIMHEADER *AHdr, int Offset) {
    if (AHdr->Version == 'ANI4') {
        if (AHdr->Constants != NULL) {
            AHdr->Constants = (unsigned short *)((int)AHdr->Constants + Offset);
        }
        if (AHdr->CurveScalesMins != NULL) {
            AHdr->CurveScalesMins = (ANI3_SCALEMIN *)((int)AHdr->CurveScalesMins + Offset);
        }
        if (AHdr->Keys != NULL) {
            AHdr->Keys = (void *)((int)AHdr->Keys + Offset);
        }
        if (AHdr->KeyTypes != NULL) {
            AHdr->KeyTypes = (unsigned short *)((int)AHdr->KeyTypes + Offset);
        }
        if (AHdr->curvesetflags != NULL) {
            AHdr->curvesetflags = (unsigned char *)((int)AHdr->curvesetflags + Offset);
        }
        if (AHdr->TangentKeys != NULL) {
            AHdr->TangentKeys = (unsigned char *)((int)AHdr->TangentKeys + Offset);
        }
    } else if (AHdr->Version == 'ANI3') {
        NUANIMDATA2 *animdata;

        Offset = (int)AHdr - ((NUANIMDATAHDR *)AHdr)->address_offset;
        ((NUANIMDATAHDR *)AHdr)->animdata = (void *)((int)((NUANIMDATAHDR *)AHdr)->animdata + Offset);
        animdata = ((NUANIMDATAHDR *)AHdr)->animdata;
        animdata->curveflags = animdata->curveflags + Offset;
        animdata->curves = animdata->curves + Offset;
        animdata->curvesetflags = animdata->curvesetflags + Offset;
    }
}

void ANI_ScaleUpRotations(ANI3_ANIMHEADER *AHdr, float Scale) {
    ANI3_SCALEMIN *CurveScalesMins;
    unsigned short *KeyTypes;
    int a;

    CurveScalesMins = AHdr->CurveScalesMins;
    if (CurveScalesMins != NULL) {
        KeyTypes = AHdr->KeyTypes;
        for (a = 0; a < AHdr->NumNodes * 9; a++) {
            if (KeyTypes[a] < 16) {
                CurveScalesMins->Min *= Scale;
                CurveScalesMins->Scale *= Scale;
                CurveScalesMins++;
            }
        }
    }
}

/* Reads an animation file into new memory and relocates it. */
void *ANI_LoadAni3File(char *Name) {
    NUFILE fh;
    int size;
    void *Data;

    Data = NULL;
    fh = NuFileOpen(Name, NUFILE_READ);
    if (fh != 0) {
        NuFileSeek(fh, 0, 2);
        size = NuFilePos(fh);
        if (size != 0) {
            Data = NuMemAllocFn(size, ".\\nuanimv3.c", 0x5f2);
            if (Data != NULL) {
                NuFileSeek(fh, 0, 0);
                NuFileRead(fh, Data, size);
                ANI_FixUpAddrs((ANI3_ANIMHEADER *)Data, (int)Data);
            }
        }
        NuFileClose(fh);
    }
    return Data;
}
