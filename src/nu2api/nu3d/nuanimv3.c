// from matohero src/nu2api/nu3d/nuanimv3.c
#include "nu2api/nu3d/nuanimbuffer.h"
#include "nu2api/nu3d/nuanimv3.h"

/* Holds every animation on its last frame (a debug switch). */
char ForcePlayEndFrame;

/* 'ANI4'/'ANI5' data starts with an ANI3_ANIMHEADER; older NUANIMDATA2 keeps the counts
 * in its own fields. */
int NuAnimNumNodes(NUANIMDATA2 *Anim) {
    if (*(int *)&Anim->_endframe >= 'ANI4' && *(int *)&Anim->_endframe <= 'ANI5') {
        return ((ANI3_ANIMHEADER *)Anim)->NumNodes;
    }
    return Anim->_nnodes;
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
    IBlend0 = *(unsigned int *)Keys >> 8;                                                                                                  \
    IValue0 = *(unsigned int *)Keys & 0xff;                                                                                                \
    IValue1 = *(unsigned int *)(Keys + CurveSize) & 0xff;                                                                                  \
    Blend = ((IBlend0 >> (ISubKey * 6)) & 0x3f) * 0.0158730205f;                                                                           \
    if (ISubKey < 3) {                                                                                                                     \
        Value0 = (float)IValue0;                                                                                                           \
        *(dst) = (((float)IValue1 - Value0) * ((((IBlend0 >> ((ISubKey + 1) * 6)) & 0x3f) * 0.0158730205f - Blend) * FrameFrac + Blend) +  \
                  Value0) *                                                                                                                \
                     CurveScalesMins->Scale +                                                                                              \
                 CurveScalesMins->Min;                                                                                                     \
    } else {                                                                                                                               \
        Value1 = (float)IValue1;                                                                                                           \
        Value0 = (float)IValue0;                                                                                                           \
        Value0 = (Value1 - Value0) * Blend + Value0;                                                                                       \
        *(dst) = (((((float)(*(unsigned int *)(Keys + CurveSize * 2) & 0xff) - Value1) *                                                   \
                        ((float)((*(unsigned int *)(Keys + CurveSize) >> 8) & 0x3f) * 0.0158730205f) +                                     \
                    Value1) -                                                                                                              \
                   Value0) *                                                                                                               \
                      FrameFrac +                                                                                                          \
                  Value0) *                                                                                                                \
                     CurveScalesMins->Scale +                                                                                              \
                 CurveScalesMins->Min;                                                                                                     \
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
