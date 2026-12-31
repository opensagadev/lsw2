// from saga-pc src/legogame/zipup.cpp
extern "C" {
#include "legoapi/cheats.h"
#include "legogame/game.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/zipup.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
}

#include "nu2api/numath/vumtx.h"

NUMTL *ropemtl;

static float ZipUpRopeHalfWidth = 0.01f;
static unsigned int ropedif = 0xff505050;
static unsigned int ZipUpRopeCheatColour = 0xff103f10;
int g_unk0064f774 = 17;
float g_unk0064f778 = 0.25f;
static float ROPELEN;
static int ZipUpRopeModulation;

extern "C" {

    void InitRopeMtl(char *name, VARIPTR *buffer, VARIPTR *buffer_end) {
        char path[64] = "stuff\\";
        if (name != NULL) {
            ropemtl = NuMtlCreate(1);
            ropemtl->attrib.utc = 0;
            ropemtl->attrib.vtc = 0;
            ropemtl->alpha = 1.0f;
            ropemtl->attrib.zmode = 0;
            ropemtl->attrib.alpha = 0;
            ropemtl->attrib.filter = 1;
            ropemtl->attrib.lighting = 0;
            NuStrCat(path, name);
            buffer->intaddr = (buffer->intaddr + 15) & ~15u;
            ropemtl->tid = NuTexRead(path, buffer, *buffer_end);
            if (ropemtl->tid == 0) {
                NuMtlDestroy(ropemtl);
                ropemtl = NULL;
            } else {
                NuMtlUpdate(ropemtl);
            }
        } else {
            ropemtl = NULL;
        }
    }

    void DrawRopeSingle(NUVEC *start, NUVEC *end, float amount, NUMTL *material, float time, float grow_time, float spacing, float scale) {
        NUVEC direction;
        float length;
        float repeats;
        NUVTX_TC1 vertices[10];
        u16 x_rotation;
        u16 z_rotation;
        NUMTX matrix;
        NUVEC position;
        NUVEC size;
        float step;
        u16 rotation;
        int segment_index;
        int segment_count;

        ROPELEN = ZipUpRopeHalfWidth * 4.0f;
        ropedif = ExtrasCheats[4].on ? ZipUpRopeCheatColour : 0xff505050;
        if (material == NULL) {
            material = ropemtl;
        }
        if (start == NULL || end == NULL) {
            return;
        }
        amount = 0.0f > (1.0f < amount ? 1.0f : amount) ? 0.0f : (1.0f < amount ? 1.0f : amount);
        direction.x = end->x - start->x;
        direction.y = end->y - start->y;
        direction.z = end->z - start->z;
        length = NuVecMag(&direction);
        length *= amount;
        repeats = length / ROPELEN;

        vertices[0].pnt.x = -ZipUpRopeHalfWidth;
        vertices[0].pnt.y = 0.0f;
        vertices[0].pnt.z = ZipUpRopeHalfWidth;
        vertices[0].nrm.x = -0.7071068f;
        vertices[0].nrm.y = 0.0f;
        vertices[0].nrm.z = 0.7071068f;
        vertices[0].tc[0] = 0.0f;
        vertices[0].tc[1] = 0.0f;
        vertices[0].diffuse = ropedif;
        vertices[1].pnt.x = -ZipUpRopeHalfWidth;
        vertices[1].pnt.y = length;
        vertices[1].pnt.z = ZipUpRopeHalfWidth;
        vertices[1].nrm.x = -0.7071068f;
        vertices[1].nrm.y = 0.0f;
        vertices[1].nrm.z = 0.7071068f;
        vertices[1].tc[0] = repeats;
        vertices[1].tc[1] = 0.0f;
        vertices[1].diffuse = ropedif;
        vertices[2].pnt.x = ZipUpRopeHalfWidth;
        vertices[2].pnt.y = 0.0f;
        vertices[2].pnt.z = ZipUpRopeHalfWidth;
        vertices[2].nrm.x = 0.7071068f;
        vertices[2].nrm.y = 0.0f;
        vertices[2].nrm.z = 0.7071068f;
        vertices[2].tc[0] = 0.0f;
        vertices[2].tc[1] = 1.0f;
        vertices[2].diffuse = ropedif;
        vertices[3].pnt.x = ZipUpRopeHalfWidth;
        vertices[3].pnt.y = length;
        vertices[3].pnt.z = ZipUpRopeHalfWidth;
        vertices[3].nrm.x = 0.7071068f;
        vertices[3].nrm.y = 0.0f;
        vertices[3].nrm.z = 0.7071068f;
        vertices[3].tc[0] = repeats;
        vertices[3].tc[1] = 1.0f;
        vertices[3].diffuse = ropedif;
        vertices[4].pnt.x = ZipUpRopeHalfWidth;
        vertices[4].pnt.y = 0.0f;
        vertices[4].pnt.z = -ZipUpRopeHalfWidth;
        vertices[4].nrm.x = 0.7071068f;
        vertices[4].nrm.y = 0.0f;
        vertices[4].nrm.z = -0.7071068f;
        vertices[4].tc[0] = 0.0f;
        vertices[4].tc[1] = 2.0f;
        vertices[4].diffuse = ropedif;
        vertices[5].pnt.x = ZipUpRopeHalfWidth;
        vertices[5].pnt.y = length;
        vertices[5].pnt.z = -ZipUpRopeHalfWidth;
        vertices[5].nrm.x = 0.7071068f;
        vertices[5].nrm.y = 0.0f;
        vertices[5].nrm.z = -0.7071068f;
        vertices[5].tc[0] = repeats;
        vertices[5].tc[1] = 2.0f;
        vertices[5].diffuse = ropedif;
        vertices[6].pnt.x = -ZipUpRopeHalfWidth;
        vertices[6].pnt.y = 0.0f;
        vertices[6].pnt.z = -ZipUpRopeHalfWidth;
        vertices[6].nrm.x = -0.7071068f;
        vertices[6].nrm.y = 0.0f;
        vertices[6].nrm.z = -0.7071068f;
        vertices[6].tc[0] = 0.0f;
        vertices[6].tc[1] = 3.0f;
        vertices[6].diffuse = ropedif;
        vertices[7].pnt.x = -ZipUpRopeHalfWidth;
        vertices[7].pnt.y = length;
        vertices[7].pnt.z = -ZipUpRopeHalfWidth;
        vertices[7].nrm.x = -0.7071068f;
        vertices[7].nrm.y = 0.0f;
        vertices[7].nrm.z = -0.7071068f;
        vertices[7].tc[0] = repeats;
        vertices[7].tc[1] = 3.0f;
        vertices[7].diffuse = ropedif;
        vertices[8].pnt.x = -ZipUpRopeHalfWidth;
        vertices[8].pnt.y = 0.0f;
        vertices[8].pnt.z = ZipUpRopeHalfWidth;
        vertices[8].nrm.x = -0.7071068f;
        vertices[8].nrm.y = 0.0f;
        vertices[8].nrm.z = 0.7071068f;
        vertices[8].tc[0] = 0.0f;
        vertices[8].tc[1] = 4.0f;
        vertices[8].diffuse = ropedif;
        vertices[9].pnt.x = -ZipUpRopeHalfWidth;
        vertices[9].pnt.y = length;
        vertices[9].pnt.z = ZipUpRopeHalfWidth;
        vertices[9].nrm.x = -0.7071068f;
        vertices[9].nrm.y = 0.0f;
        vertices[9].nrm.z = 0.7071068f;
        vertices[9].tc[0] = repeats;
        vertices[9].tc[1] = 4.0f;
        vertices[9].diffuse = ropedif;

        FindAnglesZX(&direction, &x_rotation, &z_rotation);

        VuMtxSetRotationZ(&matrix, z_rotation);
        VuMtxRotateX(&matrix, x_rotation);
        NuMtxTranslate(&matrix, start);
        NuRndrTriStrip3dClip(vertices, 10, &matrix, material);
        if (ExtrasCheats[4].on == 0 || VehicleArea != 0) {
            return;
        }
        step = ROPELEN * spacing;
        position = v000;
        rotation = 0;
        size = v000;
        segment_count = (int)(length / step);
        segment_index = 0;
        position.y = 0.0f;
        while (position.y < length) {
            float magnitude;
            if (ZipUpRopeModulation == 1) {
                if (segment_count > 0) {
                    float fraction = 1.0f - (float)segment_index / segment_count;
                    magnitude = scale * NU_COS_LUT_F(fraction * 16384.0f + 49152.0f);
                } else {
                    magnitude = scale;
                }
            } else {
                magnitude = scale;
            }
            if (time <= grow_time) {
                size.x = (1.0f + NU_COS_LUT_F((1.0f / grow_time) * time * 16384.0f + 32768.0f)) * magnitude;
                size.y = (1.0f + NU_COS_LUT_F((1.0f / grow_time) * time * 16384.0f + 32768.0f)) * magnitude;
                size.z = (1.0f + NU_COS_LUT_F((1.0f / grow_time) * time * 16384.0f + 32768.0f)) * magnitude;
            } else {
                size.x = magnitude;
                size.y = magnitude;
                size.z = magnitude;
            }
            rotation = (u16)(rotation + 0x5555);
            NuMtxSetScale(&matrix, &size);
            NuMtxTranslate(&matrix, &position);
            VuMtxRotateY(&matrix, rotation);
            VuMtxRotateZ(&matrix, z_rotation);
            VuMtxRotateX(&matrix, x_rotation);
            NuMtxTranslate(&matrix, start);
            NuSpecialDrawAt(&WORLD->level_objects[0x21c].special, &matrix);
            NuSpecialDrawAt(&WORLD->level_objects[0x21d].special, &matrix);
            NuSpecialDrawAt(&WORLD->level_objects[0x21e].special, &matrix);
            position.y += step;
            ++segment_index;
        }
    }
}
