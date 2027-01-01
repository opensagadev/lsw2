// from matohero src/nu2api/nuwin32/pcapi.cpp
#include "nu2api/nu3d/nulightparam.h"
extern "C" {
    extern int g_unk0369d550;
}

extern int pc_feature_3513e1c;

extern int pc_shadow_map_enabled;

extern "C" int pc_shadow_map_supported;

extern int pc_extra_targets_enabled;

extern int pc_extra_targets_supported;

extern "C" int pc_depth_texture_enabled;

extern "C" int pc_depth_texture_supported;

extern int pc_feature_3513dd0;

extern int pc_feature_3513e3c;

int pc_hw_feature_1;

int pc_hw_feature_1_supported;

int pc_hw_feature_4;

int pc_hw_feature_4_supported;

int pc_hw_feature_5;

int pc_hw_feature_5_supported;

int pc_hw_feature_7;

int pc_hw_feature_7_supported;

extern "C" {
    int pc_hw_feature_8; /* nurndr.c reads it */
}

int pc_hw_feature_8_supported;

extern "C" int pc_hw_feature_10 = 0;

int pc_hw_feature_10_supported;

extern "C" int PCGetHwFeature(int feature) {
    switch (feature) {
        case 0:
            return g_unk0369d550;
        case 1:
            return pc_hw_feature_1;
        case 2:
            return pc_shadow_map_enabled;
        case 3:
            return pc_extra_targets_enabled;
        case 4:
            return pc_hw_feature_4;
        case 5:
            return pc_hw_feature_5;
        case 6:
            return pc_depth_texture_enabled;
        case 7:
            return pc_hw_feature_7;
        case 8:
            return pc_hw_feature_8;
        case 9:
            return pc_feature_3513dd0;
        case 10:
            return pc_hw_feature_10;
        case 50:
            return pc_feature_3513e1c;
        case 51:
            return pc_hw_feature_1_supported;
        case 59:
            return pc_feature_3513e3c;
        case 52:
            return pc_shadow_map_supported;
        case 53:
            return pc_extra_targets_supported;
        case 54:
            return pc_hw_feature_4_supported;
        case 55:
            return pc_hw_feature_5_supported;
        case 56:
            return pc_depth_texture_supported;
        case 58:
            return pc_hw_feature_8_supported;
        case 57:
            return pc_hw_feature_7_supported;
        case 60:
            return pc_hw_feature_10_supported;
        default:
            return 0;
    }
}

/* Turns a feature on or off, if the card supports it; -1 leaves it as it is. */
extern "C" void Set_global_RenderSetting(int feature, int value) {
    if (value == -1) {
        return;
    }
    switch (feature) {
        case 0:
            if (pc_feature_3513e1c) {
                g_unk0369d550 = value;
            }
            break;
        case 1:
            if (pc_hw_feature_1_supported) {
                pc_hw_feature_1 = value;
            }
            break;
        case 2:
            if (pc_shadow_map_supported) {
                pc_shadow_map_enabled = value;
            }
            break;
        case 3:
            if (pc_extra_targets_supported) {
                pc_extra_targets_enabled = value;
            }
            break;
        case 4:
            if (pc_hw_feature_4_supported) {
                pc_hw_feature_4 = value;
            }
            break;
        case 5:
            if (pc_hw_feature_5_supported) {
                pc_hw_feature_5 = value;
            }
            break;
        case 6:
            if (pc_depth_texture_supported) {
                pc_depth_texture_enabled = value;
            }
            break;
        case 7:
            if (pc_hw_feature_7_supported) {
                pc_hw_feature_7 = value;
            }
            break;
        case 8:
            if (pc_hw_feature_8_supported) {
                pc_hw_feature_8 = value;
            }
            break;
        case 9:
            if (pc_feature_3513e3c) {
                pc_feature_3513dd0 = value;
            }
            break;
        case 10:
            if (pc_hw_feature_10_supported) {
                pc_hw_feature_10 = value;
            }
            break;
    }
}

/* Sets a feature's support and state together. Case 2 sets feature 9's flags (in the
 * original too). */
extern "C" void PCSetHwFeature(int feature, int value) {
    switch (feature) {
        case 0:
            pc_feature_3513e1c = value;
            g_unk0369d550 = value;
            break;
        case 1:
            pc_hw_feature_1_supported = value;
            pc_hw_feature_1 = value;
            break;
        case 9:
            pc_feature_3513e3c = value;
            pc_feature_3513dd0 = value;
            break;
        case 2:
            pc_feature_3513e3c = value;
            pc_feature_3513dd0 = value;
            break;
        case 3:
            pc_extra_targets_supported = value;
            pc_extra_targets_enabled = value;
            break;
        case 4:
            pc_hw_feature_4_supported = value;
            pc_hw_feature_4 = value;
            break;
        case 5:
            pc_hw_feature_5_supported = value;
            pc_hw_feature_5 = value;
            break;
        case 6:
            pc_depth_texture_supported = value;
            pc_depth_texture_enabled = value;
            break;
        case 8:
            pc_hw_feature_8_supported = value;
            pc_hw_feature_8 = value;
            break;
        case 7:
            pc_hw_feature_7_supported = value;
            pc_hw_feature_7 = value;
            break;
        case 10:
            pc_hw_feature_10_supported = value;
            pc_hw_feature_10 = value;
    }
}

extern int pc_unknown_618af4;

int FUN_0059ece0(void) {
    return pc_unknown_618af4;
}
