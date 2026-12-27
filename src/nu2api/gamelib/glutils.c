// from matohero src/nu2api/gamelib/glutils.c
#include "nu2api/gamelib/glutils.h"
#include "nu2api/nu3d/nutex.h"

/* A material for the texture in filename (read into the buffer, which is left 16-byte
 * aligned): unlit, double-sided, white, drawn with the given alpha mode, z mode and sort
 * priority. */
NUMTL *CreateAlphaBlendTexture(VARIPTR *buffer, VARIPTR buffend, char *filename, int uvmode, int alpha, int pri, int zmode) {
    NUMTL *mtl;
    int tid;

    tid = NuTexRead(filename, buffer, buffend);
    buffer->intaddr = (buffer->intaddr + 15) & ~15;
    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;
    mtl->attrib.cull = 2;
    mtl->attrib.zmode = zmode;
    mtl->attrib.lighting = 2;
    mtl->attrib.alpha = alpha;
    mtl->alpha = 0.999f;
    if (uvmode) {
        mtl->attrib.uvmode = 1;
    }
    mtl->tid = tid;
    mtl->sort_pri = pri;
    NuMtlUpdate(mtl);
    return mtl;
}
