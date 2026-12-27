// from saga-pc src/gameapi/gameliball.cpp
#include "nu2api/nu3d/nuspecial.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gamelib/edptl.h"

#include <string.h>

typedef struct edanim_param_s {
    int instance_id;
    int effect_count;
    int sound_count;
    int control_mode;
    int control_switch;
    float control_distance;
    float switch_delay;
    char effect_names[8][16];
    int effect_ids[8];
    int effect_intervals[8];
    int effect_flags[8];
    float effect_positions[8][3];
    short effect_angles[8];
    short effect_angle_ranges[8];
    float previous_time;
    char sound_names[8][16];
    int sound_ids[8];
    int sound_flags[8];
    float sound_values[8];
    NUVEC sound_positions[8];
    int platform_id;
    float bounce_impulse;
    float bounce_spring;
    float bounce_damping;
    char page;
    unsigned char unknown_2d1[3];
} EDANIM_PARAM;

extern NUGSCN *edanim_page_scene[8];
extern EDANIM_PARAM AnimParams[64];

float edanimPlayerAnimDistance(int parameter_index) {
    if (edmainQueryLocVec() != NULL) {
        struct nuhspecial_s special;
        NuGScnGetSpecial(&special, edanim_page_scene[AnimParams[parameter_index].page], AnimParams[parameter_index].instance_id);
        return NuVecDist(NuSpecialGetPos(&special), edmainQueryLocVec(), NULL);
    }
    return 0.0f;
}

extern int edanim_params_used;

void edanimFreeParam(int index) {
    if (AnimParams[index].instance_id != -1) {
        AnimParams[index].instance_id = -1;
    }
    --edanim_params_used;
}

extern int edanim_nearest;
extern int edanim_nearest_param_id;

void edanimSoundPlace(int sound_index, NUVEC *position) {
    struct nuhspecial_s special;
    NuGScnGetSpecial(&special, edbits_base_scene, edanim_nearest);
    NuVecSub(&AnimParams[edanim_nearest_param_id].sound_positions[sound_index], position, NuSpecialGetPos(&special));
}

void edanimSoundDestroy(int parameter_index, int sound_index) {
    int i;
    for (i = sound_index; i < AnimParams[parameter_index].sound_count - 1; ++i) {
        AnimParams[parameter_index].sound_ids[i] = AnimParams[parameter_index].sound_ids[i + 1];
        AnimParams[parameter_index].sound_values[i] = AnimParams[parameter_index].sound_values[i + 1];
        memcpy(&AnimParams[parameter_index].sound_positions[i], &AnimParams[parameter_index].sound_positions[i + 1], sizeof(NUVEC));
        strcpy(AnimParams[parameter_index].sound_names[i], AnimParams[parameter_index].sound_names[i + 1]);
    }
    --AnimParams[parameter_index].sound_count;
}

extern int edanim_emitrotz;
extern int edanim_emitroty;

void edanimParticlePlace(int particle_index, NUVEC *position) {
    struct nuhspecial_s special;
    NuGScnGetSpecial(&special, edbits_base_scene, edanim_nearest);
    NuVecSub((NUVEC *)AnimParams[edanim_nearest_param_id].effect_positions[particle_index], position, NuSpecialGetPos(&special));
    AnimParams[edanim_nearest_param_id].effect_angles[particle_index] = edanim_emitrotz;
    AnimParams[edanim_nearest_param_id].effect_angle_ranges[particle_index] = edanim_emitroty;
}

extern int edanim_particle_type;

void edanimParticleCreate(NUVEC *position) {
    int index = AnimParams[edanim_nearest_param_id].effect_count;
    if (index != 8 && edanim_particle_type != -1) {
        edanimParticlePlace(index, position);
        AnimParams[edanim_nearest_param_id].effect_ids[index] = edanim_particle_type;
        strcpy(AnimParams[edanim_nearest_param_id].effect_names[index], debtab[edanim_particle_type]->id);
        AnimParams[edanim_nearest_param_id].effect_intervals[index] = 60;
        AnimParams[edanim_nearest_param_id].effect_flags[index] = 0;
        ++AnimParams[edanim_nearest_param_id].effect_count;
    }
}

void edanimParticleDestroy(int parameter_index, int particle_index) {
    int index;
    for (index = particle_index; index < AnimParams[parameter_index].effect_count - 1; ++index) {
        AnimParams[parameter_index].effect_ids[index] = AnimParams[parameter_index].effect_ids[index + 1];
        AnimParams[parameter_index].effect_intervals[index] = AnimParams[parameter_index].effect_intervals[index + 1];
        AnimParams[parameter_index].effect_flags[index] = AnimParams[parameter_index].effect_flags[index + 1];
        memcpy(AnimParams[parameter_index].effect_positions[index], AnimParams[parameter_index].effect_positions[index + 1], sizeof(NUVEC));
        strcpy(AnimParams[parameter_index].effect_names[index], AnimParams[parameter_index].effect_names[index + 1]);
    }
    --AnimParams[parameter_index].effect_count;
}

extern struct eduimenu_s *edanim_switchtype_menu;

void edanimcbSetSwitchType(struct eduimenu_s *menu, struct eduiitem_s *item, unsigned int unused2) {
    edanim_switchtype_menu = NULL;
    AnimParams[edanim_nearest_param_id].control_mode = item->uval;
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

extern struct eduimenu_s *edanim_switch_menu;
void edanimcbCancelSwitchMenu(struct eduimenu_s *unused0, struct eduimenu_s *unused1);
void edanimcbSwitchTypeMenu(struct eduimenu_s *parent, struct eduiitem_s *unused1, unsigned int unused2);
void edanimcbSetSwitchId(struct eduimenu_s *unused0, struct eduiitem_s *item, unsigned int unused2);
void edanimcbSetSwitchDelay(struct eduimenu_s *unused0, struct eduiitem_s *item, unsigned int unused2);
void edanimcbSetSwitchVar(struct eduimenu_s *unused0, struct eduiitem_s *item, unsigned int unused2);

void edanimcbSwitchMenu(struct eduimenu_s *parent, struct eduiitem_s *unused1, unsigned int unused2) {
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    if (edanim_nearest == -1 || edanim_nearest_param_id == -1) {
        return;
    }
    edanim_switch_menu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, edanimcbCancelSwitchMenu, (char *)("Switch Menu"));
    if (!edanim_switch_menu) {
        return;
    }
    eduiMenuAddItem(edanim_switch_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbSwitchTypeMenu, (char *)("Switch Type...")));
    eduiMenuAddItem(edanim_switch_menu, eduiItemSliderCreateInt(0, colours, 0, edanimcbSetSwitchId, -1, 129,
                                                                AnimParams[edanim_nearest_param_id].control_switch, (char *)("Switch ID")));
    eduiMenuAddItem(edanim_switch_menu, eduiItemSliderCreate(0, colours, 0, edanimcbSetSwitchDelay, 0.0f, 20.0f,
                                                             AnimParams[edanim_nearest_param_id].switch_delay, (char *)("Switch Delay")));
    eduiMenuAddItem(edanim_switch_menu, eduiItemSliderCreate(0, colours, 0, edanimcbSetSwitchVar, 0.0f, 20.0f,
                                                             AnimParams[edanim_nearest_param_id].control_distance, (char *)("Switch Var")));
    eduiMenuAttach(parent, edanim_switch_menu);
    edanim_switch_menu->x = parent->x + 10;
    edanim_switch_menu->y = parent->y + 40;
}

extern int edanim_next_param;
extern int edanim_page_used[8];
extern int edanim_page_on[8];

void edanimParamReset(void) {
    int i;

    for (i = 0; i < 64; ++i) {
        AnimParams[i].instance_id = -1;
    }
    edanim_next_param = 0;
    edanim_params_used = 0;
    for (i = 0; i < 8; ++i) {
        edanim_page_used[i] = 0;
        edanim_page_on[i] = 0;
    }
}

void edanimStartPage(int page) {
    if (edanim_page_used[page] != 0 && edanim_page_scene[page] != NULL && edanim_page_on[page] == 0) {
        edanim_page_on[page] = 1;
    }
}

void edanimStartAllPages(void) {
    int page;

    for (page = 0; page < 8; ++page) {
        edanimStartPage(page);
    }
}

extern struct eduimenu_s *edanim_bouncy_menu;
void edanimcbCancelBouncyMenu(struct eduimenu_s *unused0, struct eduimenu_s *unused1);
void edanimcbSetBouncyPlayerGrav(struct eduimenu_s *unused0, struct eduiitem_s *item, unsigned int unused2);
void edanimcbSetBouncyTension(struct eduimenu_s *unused0, struct eduiitem_s *item, unsigned int unused2);
void edanimcbSetBouncyDamping(struct eduimenu_s *unused0, struct eduiitem_s *item, unsigned int unused2);

void edanimcbBouncyMenu(struct eduimenu_s *parent, struct eduiitem_s *unused1, unsigned int unused2) {
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    if (edanim_nearest != -1) {
        edanim_bouncy_menu = eduiMenuCreate(70, 70, 250, 300, ed_fnt, edanimcbCancelBouncyMenu, ((char *)("Bounciness")));
        if (!edanim_bouncy_menu) {
            return;
        }

        eduiMenuAddItem(edanim_bouncy_menu,
                        eduiItemSliderCreate(0, colours, 0, edanimcbSetBouncyPlayerGrav, -0.1f, 0.2f,
                                             AnimParams[edanim_nearest_param_id].bounce_impulse, ((char *)("Player Grav"))));
        eduiMenuAddItem(edanim_bouncy_menu, eduiItemSliderCreate(0, colours, 0, edanimcbSetBouncyTension, 0.0f, 1.0f,
                                                                 AnimParams[edanim_nearest_param_id].bounce_spring, ((char *)("Tension"))));
        eduiMenuAddItem(edanim_bouncy_menu,
                        eduiItemSliderCreate(0, colours, 0, edanimcbSetBouncyDamping, 0.0f, 1.0f,
                                             AnimParams[edanim_nearest_param_id].bounce_damping, ((char *)("Damping"))));

        eduiMenuAttach(parent, edanim_bouncy_menu);
        edanim_bouncy_menu->x = parent->x + 10;
        edanim_bouncy_menu->y = parent->y + 40;
    }
}

extern struct eduimenu_s *edanim_soundtype_menu;
extern int edanim_nearest_sound;

void edanimcbToggleSoundType(struct eduimenu_s *menu, struct eduiitem_s *item, unsigned int unused2) {
    edanim_soundtype_menu = NULL;
    if (!(item->highlight & 1)) {
        AnimParams[edanim_nearest_param_id].sound_flags[edanim_nearest_sound] = 0;
        AnimParams[edanim_nearest_param_id].sound_values[edanim_nearest_sound] = 1.0f;
    } else {
        AnimParams[edanim_nearest_param_id].sound_flags[edanim_nearest_sound] = 1;
        AnimParams[edanim_nearest_param_id].sound_values[edanim_nearest_sound] = 50.0f;
    }
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

extern int edanim_sound_type;

void edanimcbSetSoundType(struct eduimenu_s *menu, struct eduiitem_s *item, unsigned int unused2) {
    edanim_soundtype_menu = NULL;
    edanim_sound_type = item->uval == 0x1869f ? -1 : item->uval;
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

extern int edanim_nearest_particle;

void edanimcbToggleParticleSwitch(struct eduimenu_s *unused0, struct eduiitem_s *item, unsigned int unused2) {
    if (edanim_nearest_param_id == -1 || edanim_nearest_particle == -1) {
        return;
    }
    AnimParams[edanim_nearest_param_id].effect_flags[edanim_nearest_particle] = item->highlight & 1;
}

extern struct eduimenu_s *edanim_particletype_menu;

void edanimcbSetParticleType(struct eduimenu_s *menu, struct eduiitem_s *item, unsigned int unused2) {
    edanim_particletype_menu = NULL;
    edanim_particle_type = item->uval == 0 ? -1 : item->uval;
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

extern struct eduimenu_s *edanim_localparticletype_menu;

void edanimcbSetLocalParticleType(struct eduimenu_s *menu, struct eduiitem_s *item, unsigned int unused2) {
    edanim_localparticletype_menu = NULL;
    AnimParams[edanim_nearest_param_id].effect_ids[edanim_nearest_particle] = item->uval;
    strcpy(AnimParams[edanim_nearest_param_id].effect_names[edanim_nearest_particle], debtab[edanim_nearest_particle]->id);
    edanim_particle_type = item->uval;
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

extern struct eduimenu_s *edanim_localparticle_menu;
void edanimcbCancelLocalParticleMenu(struct eduimenu_s *unused0, struct eduimenu_s *unused1);
void edanimcbLocalParticleTypeMenu(struct eduimenu_s *parent, struct eduiitem_s *unused1, unsigned int unused2);
void edanimcbSetParticleRate(struct eduimenu_s *unused0, struct eduiitem_s *item, unsigned int unused2);

void edanimcbLocalParticleMenu(struct eduimenu_s *parent, struct eduiitem_s *unused1, unsigned int unused2) {
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    if (edanim_nearest_particle != -1) {
        edanim_localparticle_menu =
            eduiMenuCreate(70, 70, 250, 300, ed_fnt, edanimcbCancelLocalParticleMenu, ((char *)("Highlighted Particle Settings")));
        if (!edanim_localparticle_menu) {
            return;
        }

        eduiMenuAddItem(edanim_localparticle_menu,
                        eduiItemSelCreate(1, colours, 0, 0, edanimcbLocalParticleTypeMenu, ((char *)("Highlighted Particle Type..."))));
        eduiMenuAddItem(edanim_localparticle_menu,
                        eduiItemSliderCreateInt(0, colours, 0, edanimcbSetParticleRate, 0, 300,
                                                AnimParams[edanim_nearest_param_id].effect_intervals[edanim_nearest_particle],
                                                ((char *)("Particles Per Sec"))));
        eduiMenuAddItem(edanim_localparticle_menu,
                        eduiItemToggleCreate(0, colours, AnimParams[edanim_nearest_param_id].effect_flags[edanim_nearest_particle], 1,
                                             edanimcbToggleParticleSwitch, ((char *)("Only On Moving"))));

        eduiMenuAttach(parent, edanim_localparticle_menu);
        edanim_localparticle_menu->x = parent->x + 10;
        edanim_localparticle_menu->y = parent->y + 40;
    }
}

int saveloadLoadSlot(int slot, void *buffer, int size);

void edanimcbMCTBCardLoadSlot(struct eduimenu_s *menu, struct eduiitem_s *item, unsigned int unused2) {
    char data[32];
    if (saveloadLoadSlot(item->uval, data, sizeof(data))) {
        eduiCreateMessageMenu(menu, data, 1);
    } else {
        eduiCreateMessageMenu(menu, (char *)("Load Error"), 0);
    }
}

int saveloadDeleteSlot(int slot);

void edanimcbMCTBCardDeleteSlot(struct eduimenu_s *menu, struct eduiitem_s *item, unsigned int unused2) {
    if (saveloadDeleteSlot(item->uval)) {
        eduiCreateMessageMenu(menu, (char *)("Delete OK"), 1);
    } else {
        eduiCreateMessageMenu(menu, (char *)("Delete Error"), 0);
    }
}

extern struct eduimenu_s *edanim_mctb_menu;
void edanimcbCancelMCTBMenu(struct eduimenu_s *unused0, struct eduimenu_s *unused1);
void edanimcbMCTBCardPresent(struct eduimenu_s *menu, struct eduiitem_s *unused1, unsigned int unused2);
void edanimcbMCTBCardType(struct eduimenu_s *menu, struct eduiitem_s *unused1, unsigned int unused2);
void edanimcbMCTBCardCheckFormat(struct eduimenu_s *menu, struct eduiitem_s *unused1, unsigned int unused2);
void edanimcbMCTBCardFreeSpace(struct eduimenu_s *menu, struct eduiitem_s *unused1, unsigned int unused2);
void edanimcbMCTBCardSlotsUsed(struct eduimenu_s *menu, struct eduiitem_s *unused1, unsigned int unused2);
void edanimcbMCTBCardSaveSlot(struct eduimenu_s *menu, struct eduiitem_s *item, unsigned int unused2);
void edanimcbMCTBCardFormat(struct eduimenu_s *menu, struct eduiitem_s *unused1, unsigned int unused2);
void edanimcbMCTBCardUnFormat(struct eduimenu_s *menu, struct eduiitem_s *unused1, unsigned int unused2);
void edanimcbMCTBCardWriteKeyCard(struct eduimenu_s *menu, struct eduiitem_s *unused1, unsigned int unused2);
void edanimcbMCTBCardCheckKeyCard(struct eduimenu_s *menu, struct eduiitem_s *unused1, unsigned int unused2);

void edanimcbMCTBMenu(struct eduimenu_s *parent, struct eduiitem_s *unused1, unsigned int unused2) {
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    edanim_mctb_menu = eduiMenuCreate(70, 70, 250, 250, ed_fnt, edanimcbCancelMCTBMenu, (char *)("Memory Card Test Menu"));
    if (!edanim_mctb_menu) {
        return;
    }
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardPresent, (char *)("Card Present Test")));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardType, (char *)("Card Type Test")));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardCheckFormat, (char *)("Card Format Test")));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardFreeSpace, (char *)("Card Free Space")));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardSlotsUsed, (char *)("Card Slots Used")));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(0, colours, 0, 0, edanimcbMCTBCardSaveSlot, (char *)("Card Save Slot 0")));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(0, colours, 0, 0, edanimcbMCTBCardLoadSlot, (char *)("Card Load Slot 0")));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(0, colours, 0, 0, edanimcbMCTBCardDeleteSlot, (char *)("Card Delete Slot 0")));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardSaveSlot, (char *)("Card Save Slot 1")));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardLoadSlot, (char *)("Card Load Slot 1")));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardDeleteSlot, (char *)("Card Delete Slot 1")));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardFormat, (char *)("Format Card")));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardUnFormat, (char *)("Unformat Card")));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardWriteKeyCard, (char *)("Write KeyCard")));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardCheckKeyCard, (char *)("Check KeyCard")));
    eduiMenuAttach(parent, edanim_mctb_menu);
    edanim_mctb_menu->x = parent->x + 10;
    edanim_mctb_menu->y = parent->y + 40;
}

extern int edanim_particle_mode;

void edanimEnter() {
    edanim_nearest = -1;
    edanim_nearest_param_id = -1;
    edanim_nearest_particle = -1;
    edanim_particle_mode = 0;
    edanim_particle_type = -1;
    edanim_sound_type = -1;
}

typedef struct FRAME_PAD {
    int device;
    int slot;
    int stage;
    int id;
    int digital_left_x;
    int digital_left_y;
    int digital_right_x;
    int digital_right_y;
    float left_x_normal;
    float left_y_normal;
    float left_x_unknown;
    float left_y_unknown;
    float left_x_unknown2;
    float left_y_unknown2;
    float right_x_normal;
    float right_y_normal;
    float right_x_unknown;
    float right_y_unknown;
    float right_x_unknown2;
    float right_y_unknown2;
    unsigned char reserved_50[0x20];
    unsigned int digital_buttons;
    unsigned int digital_buttons_prev;
    unsigned int digital_buttons_pressed;
    unsigned int digital_buttons_released;

    union {
        unsigned int flags;

        struct {
            int has_analog_sticks : 1;
            int has_analog_buttons : 1;
            int is_valid : 1;
            int must_have_analog_sticks : 1;
        };
    };

    unsigned char reserved_84[4];
    unsigned char deadzone;
    unsigned char deadzone_max;
    unsigned char button_threshold;
    unsigned char reserved_8b[5];
    unsigned char analog_right_x;
    unsigned char analog_right_y;
    unsigned char analog_left_x;
    unsigned char analog_left_y;
    unsigned char analog_left_pad_right;
    unsigned char analog_left_pad_left;
    unsigned char analog_left_pad_up;
    unsigned char analog_left_pad_down;
    unsigned char analog_triangle;
    unsigned char analog_circle;
    unsigned char analog_cross;
    unsigned char analog_square;
    unsigned char analog_l1;
    unsigned char analog_r1;
    unsigned char analog_l2;
    unsigned char analog_r2;
    unsigned char extra_axis_x;
    unsigned char extra_axis_y;
    unsigned char reserved_a2[2];
} FRAME_PAD;

#define PAD_BUTTON_START 0x800
extern struct eduimenu_s *edanim_active_menu;
void edanimDoInput(struct FRAME_PAD *pad);
void edanimDetermineNearestParticle(float distance);
extern int edanim_sound_mode;
void edanimDetermineNearestSound(float distance);
void edanimDetermineNearestAnim(float distance);

int edanimProc(float delta_time, struct FRAME_PAD *pad) {
    if (edanim_active_menu) {
        eduiMenuProcess(edanim_active_menu, delta_time, pad);
        return 0;
    }
    edanimDoInput(pad);
    if (edanim_particle_mode) {
        edanimDetermineNearestParticle(1.0f);
    } else if (edanim_sound_mode) {
        edanimDetermineNearestSound(1.0f);
    } else {
        edanimDetermineNearestAnim(1.0f);
    }
    if (pad->digital_buttons_pressed & PAD_BUTTON_START) {
        edanim_particle_mode = 0;
        return 1;
    }
    return 0;
}

#define DEBRIS_GENERATOR_NORMAL 0
extern NUMTL *edanim_mtl;

void edanimRenderParticleEmitters(int parameter_index) {
    struct nuhspecial_s special;
    NUVEC *base_position;
    int particle;
    int colour;
    NuGScnGetSpecial(&special, edbits_base_scene, AnimParams[parameter_index].instance_id);
    base_position = NuSpecialGetPos(&special);
    for (particle = 0; particle < AnimParams[parameter_index].effect_count; ++particle) {
        if (AnimParams[parameter_index].effect_ids[particle] == -1) {
            continue;
        }
        if (edanim_particle_mode && edanim_nearest_particle == particle) {
            debinftype *definition = debtab[AnimParams[parameter_index].effect_ids[particle]];
            if (definition->gensort == DEBRIS_GENERATOR_NORMAL) {
                edbitsDrawCube(base_position->x + AnimParams[parameter_index].effect_positions[particle][0],
                               base_position->y + AnimParams[parameter_index].effect_positions[particle][1],
                               base_position->z + AnimParams[parameter_index].effect_positions[particle][2], definition->variable_start.x,
                               definition->variable_start.y, definition->variable_start.z, edanim_emitrotz, edanim_emitroty, 0, 0, 0,
                               0xff008000, edanim_mtl);
            }
            colour = 0xff00ff00;
        } else {
            colour = 0xffffffff;
        }
        edbitsDrawDiagonalCross(base_position->x + AnimParams[parameter_index].effect_positions[particle][0],
                                base_position->y + AnimParams[parameter_index].effect_positions[particle][1],
                                base_position->z + AnimParams[parameter_index].effect_positions[particle][2], 0.25f, colour, edanim_mtl);
    }
}

void edanimRenderSoundEmitters(int parameter_index) {
    struct nuhspecial_s special;
    NUVEC *base_position;
    int sound;
    int colour;
    NuGScnGetSpecial(&special, edbits_base_scene, AnimParams[parameter_index].instance_id);
    base_position = NuSpecialGetPos(&special);
    for (sound = 0; sound < AnimParams[parameter_index].sound_count; ++sound) {
        if (AnimParams[parameter_index].sound_flags[sound] == -1) {
            continue;
        }
        colour = edanim_sound_mode && edanim_nearest_sound == sound ? 0xffff0000 : 0xffffffff;
        edbitsDrawDiagonalCross(base_position->x + AnimParams[parameter_index].sound_positions[sound].x,
                                base_position->y + AnimParams[parameter_index].sound_positions[sound].y,
                                base_position->z + AnimParams[parameter_index].sound_positions[sound].z, 0.25f, colour, edanim_mtl);
    }
}
