// from saga-pc src/nu2api/socksysall.c
#include "gameapi/ai/aisys/socksys.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/nu3d/nuspline.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nufpar.h"
#include "gameapi/gamelib/audio.h"
#include <stdio.h>
#include <string.h>

/* What a sock block is parsed with: the system and the sock being configured. */
float NewShadow(NUVEC *ppos, float size, float ytol, int extramask);

typedef struct SOCKPAR_CONTEXT {
    unsigned int reserved[2];
    SOCKSYS *sock_sys;
    SOCK *sock;
    int index;
} SOCKPAR_CONTEXT;

static void SockParCircuit(NUFPAR *parser, void *context);
static void SockParCurSpeed(NUFPAR *parser, void *context);
static void SockParMidRangeInner(NUFPAR *parser, void *context);
static void SockParMidRangeOuter(NUFPAR *parser, void *context);
static void SockParMidforceYscale(NUFPAR *parser, void *context);
static void SockParMidforce(NUFPAR *parser, void *context);
static void SockParMidForceDown(NUFPAR *parser, void *context);
static void SockParCamScaleLateral(NUFPAR *parser, void *context);
static void SockParCamLookRatio(NUFPAR *parser, void *context);
static void SockParCamLockRatioY(NUFPAR *parser, void *context);
static void SockParCamPosSeek(NUFPAR *parser, void *context);
static void SockParCamAngSeek(NUFPAR *parser, void *context);
static void SockParCamSegAhead(NUFPAR *parser, void *context);
static void SockParCamLateralRatio(NUFPAR *parser, void *context);
static void SockParCamVerticalRatio(NUFPAR *parser, void *context);
static void SockParCamXOffset(NUFPAR *parser, void *context);
static void SockParCamYOffset(NUFPAR *parser, void *context);
static void SockParCamZOffset(NUFPAR *parser, void *context);
static void SockParCamRailOffset(NUFPAR *parser, void *context);
static void SockParOffsetBlendRatio(NUFPAR *parser, void *context);
static void SockParOffsetBlendXRatio(NUFPAR *parser, void *context);
static void SockParOffsetBlendYRatio(NUFPAR *parser, void *context);
static void SockParOffsetBlendZRatio(NUFPAR *parser, void *context);
static void SockParCamDistToTargetXZ(NUFPAR *parser, void *context);
static void SockParCamDistToTarget(NUFPAR *parser, void *context);
static void SockParCamDistRatio(NUFPAR *parser, void *context);
static void SockParYLimits(NUFPAR *parser, void *context);
static void SockParMoveAngle(NUFPAR *parser, void *context);
static void SockParCamBehind(NUFPAR *parser, void *context);
static void SockParCamBlendTime(NUFPAR *parser, void *context);
static void SockParCam1Zoom(NUFPAR *parser, void *context);
static void SockParPullbackRatio(NUFPAR *parser, void *context);
static void SockParPullbackRatioXZ(NUFPAR *parser, void *context);
static void SockParPlayerDrift(NUFPAR *parser, void *context);
static void SockParCamHeightAboveTerrain(NUFPAR *parser, void *context);
static void SockParCamShake(NUFPAR *parser, void *context);
static void SockParMisc1(NUFPAR *parser, void *context);
static void SockParMisc2(NUFPAR *parser, void *context);
static void SockParIgnore(NUFPAR *parser, void *context);
static void SockParTurnOff(NUFPAR *parser, void *context);

int complexsockposition_forcesock = -1;

static char *tSockCAM = "sock_cam_";
static char *tSockA = "sock_a_";
static char *tSockB = "sock_b_";
static char *tSockC = "sock_c_";
static char *tSockD = "sock_d_";
static char *tSockMID = "sock_mid_";
static char *tSockLEFT = "sock_left_";
static char *tSockRIGHT = "sock_right_";
static char *tSockLOOK = "sock_look_";
static char *tSockLATERAL = "sock_lateral_";
static char *tSockTRACKIN = "sock_trackin_";

static NUVEC temp_sockmidpos = {0};
static NUVEC temp_sockcampos = {0};

int TempSPosCount;
NUVEC temp_pos;
SOCKPOSITION TempSPosList[4];
int TempSPos[14];
SOCKPOSITION *TempBestSPos;
unsigned int TempSLoc[2];

static NUFPCOMJMPCTX SockSys_ConfigKeywords[] = {
    {"circuit", SockParCircuit},
    {"current_speed", SockParCurSpeed},
    {"mid_range_inner", SockParMidRangeInner},
    {"mid_range_outer", SockParMidRangeOuter},
    {"mid_force_yscale", SockParMidforceYscale},
    {"mid_force", SockParMidforce},
    {"mid_force_down", SockParMidForceDown},
    {"cam_scale_lateral", SockParCamScaleLateral},
    {"cam_look_ratio", SockParCamLookRatio},
    {"cam_look_ratio_y", SockParCamLockRatioY},
    {"campos_seek", SockParCamPosSeek},
    {"camang_seek", SockParCamAngSeek},
    {"cam_segments_ahead", SockParCamSegAhead},
    {"cam_lateral_ratio", SockParCamLateralRatio},
    {"cam_vertical_ratio", SockParCamVerticalRatio},
    {"cam_x_offset", SockParCamXOffset},
    {"cam_y_offset", SockParCamYOffset},
    {"cam_z_offset", SockParCamZOffset},
    {"cam_rail_offset", SockParCamRailOffset},
    {"cam_arena_offset", SockParCamRailOffset},
    {"offset_blend_ratio", SockParOffsetBlendRatio},
    {"offset_blend_x_ratio", SockParOffsetBlendXRatio},
    {"offset_blend_y_ratio", SockParOffsetBlendYRatio},
    {"offset_blend_z_ratio", SockParOffsetBlendZRatio},
    {"cam_dist_to_target_xz", SockParCamDistToTargetXZ},
    {"cam_dist_to_target", SockParCamDistToTarget},
    {"cam_dist_ratio", SockParCamDistRatio},
    {"y_limits", SockParYLimits},
    {"move_angle", SockParMoveAngle},
    {"cam_behind_setting", SockParCamBehind},
    {"cam_blend_time", SockParCamBlendTime},
    {"cam_1player_zoom", SockParCam1Zoom},
    {"cam_pullback_ratio", SockParPullbackRatio},
    {"cam_pullback_ratio_xz", SockParPullbackRatioXZ},
    {"player_drift", SockParPlayerDrift},
    {"cam_height_above_terrain", SockParCamHeightAboveTerrain},
    {"cam_shake", SockParCamShake},
    {"set_misc_1", SockParMisc1},
    {"set_misc_2", SockParMisc2},
    {"ignore_socks", SockParIgnore},
    {"turn_off", SockParTurnOff},
    {NULL, NULL},
};

/* The SDK's inline NuFabs (nufloat.h): a masked copy of the float bits. */
static float SockFabs(float f) {
    float rv;

    *(int *)&rv = *(int *)&f & 0x7fffffff;
    return rv;
}

// The SDK's NuFdiv: 0 when either operand is 0.
static float SockFdiv(float a, float b) {
    if (a == 0.0f || b == 0.0f) {
        return 0.0f;
    }
    return a / b;
}

/* The signed difference of two 16-bit angles, in -0x8000..0x8000. */
static int SockAngleDifference(u16 from, u16 to) {
    int difference = to - from;
    if (difference > 0x8000) {
        difference -= 0x10000;
    } else if (difference < -0x8000) {
        difference += 0x10000;
    }
    return difference;
}

static void AdjustMinMaxBox(NUVEC *pnt, NUVEC *min, NUVEC *max) {
    if (pnt->x < min->x) {
        min->x = pnt->x;
    }
    if (pnt->x > max->x) {
        max->x = pnt->x;
    }
    if (pnt->y < min->y) {
        min->y = pnt->y;
    }
    if (pnt->y > max->y) {
        max->y = pnt->y;
    }
    if (pnt->z < min->z) {
        min->z = pnt->z;
    }
    if (pnt->z > max->z) {
        max->z = pnt->z;
    }
}

static float SockSplineLength(NUGSPLINE *spline, int closed) {
    int segment_count;
    int segment;
    int next;
    float length;
    NUVEC *previous;
    NUVEC *point;
    NUVEC difference;

    if (spline == NULL || spline->len < 2) {
        return 0.0f;
    }
    if (closed != 0) {
        segment_count = spline->len;
    } else {
        segment_count = spline->len - 1;
    }
    length = 0.0f;
    previous = ((NUVEC *)spline->pts);
    for (segment = 0; segment < segment_count; ++segment) {
        if (segment == spline->len - 1) {
            next = 0;
        } else {
            next = segment + 1;
        }
        point = &((NUVEC *)spline->pts)[next];
        NuVecSub(&difference, point, previous);
        length += NuVecMag(&difference);
        previous = point;
    }
    return length;
}

static int SockOnOrOutsidePlane(NUVEC *point, NUVEC *plane_point, NUVEC *normal) {
    return normal->x * (point->x - plane_point->x) + normal->y * (point->y - plane_point->y) + normal->z * (point->z - plane_point->z) >=
           0.0f;
}

static int InsideLineXZ(float x, float z, float x0, float z0, float x1, float z1) {
    return (x - x0) * (z1 - z0) + (x0 - x1) * (z - z0) >= 0.0f;
}

static float DistanceToPlane(NUVEC *point, NUVEC *plane_point, NUVEC *normal) {
    return ((point->y - plane_point->y) * normal->y) + ((point->z - plane_point->z) * normal->z) +
           ((point->x - plane_point->x) * normal->x);
}

float RatioBetweenPlanes(NUVEC *point, NUVEC *point_a, NUVEC *normal_a, NUVEC *point_b, NUVEC *normal_b) {
    float distance_a;
    float distance_b;

    distance_a = DistanceToPlane(point, point_a, normal_a);
    distance_b = DistanceToPlane(point, point_b, normal_b);
    return distance_a / (distance_a + distance_b);
}

float SockDistanceToLineXZ(NUVEC *point, NUVEC *line_a, NUVEC *line_b) {
    u16 angle;

    union {
        float value;
        unsigned int bits;
    } result, absolute;

    angle = (u16)-NuAtan2D(line_b->x - line_a->x, line_b->z - line_a->z);
    result.value =
        NuTrigTable[((angle + 0x4000) >> 1) & 0x7fff] * (point->x - line_a->x) + NuTrigTable[angle >> 1] * (point->z - line_a->z);
    absolute.bits = result.bits & 0x7fffffffu;
    return absolute.value;
}

float SockRatioBetweenEdgesXZ(NUVEC *point, NUVEC *edge_a0, NUVEC *edge_a1, NUVEC *edge_b0, NUVEC *edge_b1) {
    float distance_a;
    float distance_b;

    distance_a = SockDistanceToLineXZ(point, edge_a0, edge_a1);
    distance_b = SockDistanceToLineXZ(point, edge_b0, edge_b1);
    return distance_a / (distance_a + distance_b);
}

SOCKSYS *SockSysInit(VARIPTR *buf, VARIPTR buf_end, NUGSCN *gscn) {
    SOCKSYS *sys;
    int i;
    int j;
    SOCK *sock;
    int len;
    float extent_z;
    char name[256];

    buf->intaddr = (buf->intaddr + 3) & ~3u;
    if (buf->intaddr + sizeof(SOCKSYS) + 32 * sizeof(SOCK) >= buf_end.intaddr) {
        return NULL;
    }

    sys = buf->voidptr;
    buf->voidptr = (char *)buf->voidptr + sizeof(SOCKSYS);
    sys->socks = buf->voidptr;
    buf->voidptr = (char *)buf->voidptr + 32 * sizeof(SOCK);
    sys->count = 0;
    memset(sys->socks, 0, 32 * sizeof(SOCK));
    if (gscn != NULL) {
        sock = sys->socks;
        for (i = 0; i < 0x20; i++, sock++) {
            sock->look_scale = 1.0f;
            sock->look_width = 1.0f;
            sock->look_height = 1.0f;
            sock->look_ratio_xz = 1.0f;
            sock->look_ratio_y = 1.0f;
            sock->cam_pos_seek = 5.0f;
            sock->cam_angle_seek = 5.0f;
            sprintf(sock->name, "%.2i", i);
            sock->overlap_blend_ratio = 0.5f;
            sprintf(name, "%s%.2i", tSockCAM, i);
            sock->cam = NuSplineFind(gscn, name);
            if (sock->cam == NULL) {
                continue;
            }
            len = sock->cam->len;
            if (len >= 2) {
                sock->length = len - 1;
                sprintf(name, "%s%.2i", tSockA, i);
                sock->a = NuSplineFind(gscn, name);
                if (sock->a == NULL) {
                    continue;
                }
                if (sock->a->len != len) {
                    continue;
                }
                sprintf(name, "%s%.2i", tSockB, i);
                sock->b = NuSplineFind(gscn, name);
                if (sock->b == NULL) {
                    continue;
                }
                if (sock->b->len != len) {
                    continue;
                }
                sprintf(name, "%s%.2i", tSockC, i);
                sock->c = NuSplineFind(gscn, name);
                if (sock->c == NULL) {
                    sock->flags |= SOCK_FLAG_NO_CD;
                } else if (sock->c->len != len) {
                    sock->flags |= SOCK_FLAG_NO_CD;
                }
                if ((sock->flags & SOCK_FLAG_NO_CD) == 0) {
                    sprintf(name, "%s%.2i", tSockD, i);
                    sock->d = NuSplineFind(gscn, name);
                    if (sock->d == NULL) {
                        sock->flags |= SOCK_FLAG_NO_CD;
                    } else if (sock->d->len != len) {
                        sock->flags |= SOCK_FLAG_NO_CD;
                    }
                }
                sprintf(name, "%s%.2i", tSockMID, i);
                sock->mid = NuSplineFind(gscn, name);
                if ((sock->mid != NULL) && (sock->mid->len != len)) {
                    sock->mid = NULL;
                }
                sprintf(name, "%s%.2i", tSockLEFT, i);
                sock->left = NuSplineFind(gscn, name);
                if ((sock->left != NULL) && (sock->left->len != len)) {
                    sock->left = NULL;
                }
                sprintf(name, "%s%.2i", tSockRIGHT, i);
                sock->right = NuSplineFind(gscn, name);
                if ((sock->right != NULL) && (sock->right->len != len)) {
                    sock->right = NULL;
                }
                sprintf(name, "%s%.2i", tSockLOOK, i);
                sock->look = NuSplineFind(gscn, name);
                if ((sock->look != NULL) && (sock->look->len != len)) {
                    sock->look = NULL;
                }
                sprintf(name, "%s%.2i", tSockLATERAL, i);
                sock->lateral = NuSplineFind(gscn, name);
                if ((sock->lateral != NULL) && (sock->lateral->len != len)) {
                    sock->lateral = NULL;
                }
                sprintf(name, "%s%.2i", tSockTRACKIN, i);
                sock->trackin = NuSplineFind(gscn, name);
                if ((sock->trackin != NULL) && (sock->trackin->len != len)) {
                    sock->trackin = NULL;
                }
                sock->max = ((NUVEC *)sock->a->pts)[0];
                sock->min = sock->max;
                for (j = 0; j < len; j++) {
                    AdjustMinMaxBox(&((NUVEC *)sock->a->pts)[j], &sock->min, &sock->max);
                    AdjustMinMaxBox(&((NUVEC *)sock->b->pts)[j], &sock->min, &sock->max);
                    if ((sock->flags & SOCK_FLAG_NO_CD) == 0) {
                        AdjustMinMaxBox(&((NUVEC *)sock->c->pts)[j], &sock->min, &sock->max);
                        AdjustMinMaxBox(&((NUVEC *)sock->d->pts)[j], &sock->min, &sock->max);
                    }
                }
                sock->center.x = (sock->min.x + sock->max.x) * 0.5f;
                sock->center.y = (sock->min.y + sock->max.y) * 0.5f;
                sock->center.z = (sock->min.z + sock->max.z) * 0.5f;
                sock->extent = sock->max.x - sock->center.x;
                extent_z = sock->max.z - sock->center.z;
                if (extent_z < sock->extent) {
                    sock->extent = extent_z;
                }
                sock->valid = 1;
                sys->count++;
            }
        }
    }
    return sys;
}

static void SockEdgeAnglesXY(NUVEC *from, NUVEC *to, u16 *x, u16 *y) {
    float dx;
    float dz;

    dx = to->x - from->x;
    dz = to->z - from->z;
    *x = (u16)-NuAtan2D(to->y - from->y, NuFsqrt(dx * dx + dz * dz));
    *y = (u16)NuAtan2D(dx, dz);
}

SOCKROT *SockRailAngles(SOCK *sock, NUGSPLINE *spline, SOCKROT *rotations) {
    int point;
    int length;
    for (point = 0; point < (length = sock->cam->len); ++point, ++rotations) {
        int previous;
        int next;
        NUVEC previous_pos;
        NUVEC position;
        NUVEC next_pos;
        float midpoint_scale;
        u16 x[2];
        u16 y[2];
        int edge_count;

        previous = point - 1;
        if (previous < 0) {
            previous = length - 1;
        }
        next = point + 1;
        if (next >= length) {
            next = 0;
        }
        if (spline != NULL) {
            previous_pos = ((NUVEC *)spline->pts)[previous];
            position = ((NUVEC *)spline->pts)[point];
            next_pos = ((NUVEC *)spline->pts)[next];
        } else {
            NuVecAdd(&previous_pos, &((NUVEC *)sock->a->pts)[previous], &((NUVEC *)sock->b->pts)[previous]);
            if ((sock->flags & 1) == 0) {
                NuVecAdd(&previous_pos, &previous_pos, &((NUVEC *)sock->c->pts)[previous]);
                NuVecAdd(&previous_pos, &previous_pos, &((NUVEC *)sock->d->pts)[previous]);
                midpoint_scale = 0.25f;
            } else {
                midpoint_scale = 0.5f;
            }
            NuVecScale(&previous_pos, &previous_pos, midpoint_scale);
            NuVecAdd(&position, &((NUVEC *)sock->a->pts)[point], &((NUVEC *)sock->b->pts)[point]);
            if ((sock->flags & 1) == 0) {
                NuVecAdd(&position, &position, &((NUVEC *)sock->c->pts)[point]);
                NuVecAdd(&position, &position, &((NUVEC *)sock->d->pts)[point]);
                midpoint_scale = 0.25f;
            } else {
                midpoint_scale = 0.5f;
            }
            NuVecScale(&position, &position, midpoint_scale);
            NuVecAdd(&next_pos, &((NUVEC *)sock->a->pts)[next], &((NUVEC *)sock->b->pts)[next]);
            if ((sock->flags & 1) == 0) {
                NuVecAdd(&next_pos, &next_pos, &((NUVEC *)sock->c->pts)[next]);
                NuVecAdd(&next_pos, &next_pos, &((NUVEC *)sock->d->pts)[next]);
                midpoint_scale = 0.25f;
            } else {
                midpoint_scale = 0.5f;
            }
            NuVecScale(&next_pos, &next_pos, midpoint_scale);
        }
        x[0] = x[1] = 0;
        y[0] = y[1] = 0;
        edge_count = 2;
        if (point == 0) {
            if (sock->looped == 0) {
                SockEdgeAnglesXY(&position, &next_pos, &x[0], &y[0]);
                edge_count = 1;
            }
        } else if (point == sock->cam->len - 1 && sock->looped == 0) {
            SockEdgeAnglesXY(&previous_pos, &position, &x[0], &y[0]);
            edge_count = 1;
        }
        if (edge_count == 2) {
            SockEdgeAnglesXY(&previous_pos, &position, &x[0], &y[0]);
            SockEdgeAnglesXY(&position, &next_pos, &x[1], &y[1]);
        }
        rotations->x = x[0];
        rotations->y = y[0];
        if (edge_count > 1) {
            rotations->x += SockAngleDifference(x[0], x[1]) / 2;
            rotations->y += SockAngleDifference(y[0], y[1]) / 2;
        }
    }
    return rotations;
}

void SockSysPointAlongSpline(NUVEC *result, NUGSPLINE *spline, int segment, int next_segment, float ratio) {
    NUVEC *from;
    NUVEC *to;

    from = &((NUVEC *)spline->pts)[segment];
    to = &((NUVEC *)spline->pts)[next_segment];
    result->x = from->x + ((to->x - from->x) * ratio);
    result->y = from->y + ((to->y - from->y) * ratio);
    result->z = from->z + ((to->z - from->z) * ratio);
}

int SockSysTrackInSplineInfo(SOCKSYS *system, SOCKPOSITION *position, NUVEC *point, float *distance) {
    if (position != NULL && position->sock_index != -1 && system != NULL && system->socks[position->sock_index].valid != 0 &&
        system->socks[position->sock_index].trackin != NULL) {
        NUVEC temporary;

        if (point == NULL) {
            point = &temporary;
        }
        SockSysPointAlongSpline(point, system->socks[position->sock_index].trackin, position->segment, position->next_segment,
                                position->ratio);
        if (distance != NULL) {
            *distance = NuVecDist(point, &position->midpoint, NULL);
        }
        return 1;
    }
    return 0;
}

static void FillSockPosition(SOCKSYS *sock_sys, SOCKPOSITION *position) {
    SOCK *sock;
    int segment;
    int next;
    int delta;

    if (sock_sys == NULL) {
        return;
    }
    sock = &sock_sys->socks[position->sock_index];
    segment = position->segment;
    next = position->next_segment;
    SockSysPointAlongSpline(&temp_sockcampos, sock->cam, segment, next, position->ratio);

    delta = SockAngleDifference(sock->cam_rotations[segment].x, sock->cam_rotations[next].x);
    position->camera_rotation.x = (int)(((float)delta * position->ratio) + (float)sock->cam_rotations[segment].x);
    delta = SockAngleDifference(sock->cam_rotations[segment].y, sock->cam_rotations[next].y);
    position->camera_rotation.y = (int)(((float)delta * position->ratio) + (float)sock->cam_rotations[segment].y);

    delta = SockAngleDifference(sock->mid_rotations[segment].x, sock->mid_rotations[next].x);
    position->midpoint_rotation.x = (int)(((float)delta * position->ratio) + (float)sock->mid_rotations[segment].x);
    delta = SockAngleDifference(sock->mid_rotations[segment].y, sock->mid_rotations[next].y);
    position->midpoint_rotation.y = (int)(((float)delta * position->ratio) + (float)sock->mid_rotations[segment].y);

    position->distance = (float)position->segment + position->ratio;
    position->normalized_distance = position->distance / (float)(sock->looped != 0 ? sock->length + 1 : sock->length);
}

static void SockSysPointAlongMID(SOCK *sock, SOCKPOSITION *position, NUVEC *result) {
    NUVEC *from;
    NUVEC *to;

    if (sock->mid != NULL) {
        from = &((NUVEC *)sock->mid->pts)[position->segment];
        to = &((NUVEC *)sock->mid->pts)[position->next_segment];
    } else {
        from = &sock->segments[position->segment].midpoint;
        to = &sock->segments[position->segment].next_midpoint;
    }
    if (result == NULL) {
        result = &temp_sockmidpos;
    }
    result->x = from->x + (to->x - from->x) * position->ratio;
    result->y = from->y + (to->y - from->y) * position->ratio;
    result->z = from->z + (to->z - from->z) * position->ratio;
}

static float BestSockPosition(SOCKSYS *sock_sys, NUVEC *point, SOCKPOSITION *result, int sock_index, int prior_segment) {
    NUVEC *a0 = NULL;
    NUVEC *b0 = NULL;
    NUVEC *c0 = NULL;
    NUVEC *d0 = NULL;
    NUVEC *a1 = NULL;
    NUVEC *b1 = NULL;
    NUVEC *c1 = NULL;
    NUVEC *d1 = NULL;
    int segment = 0;
    int next = 0;
    int initial_segment = 0;
    int ascending_segment = 0;
    int descending_segment = 0;
    int direction = 0;
    int exhausted_directions = 0;
    int segment_count = 0;
    SOCK *sock = NULL;
    float distance_squared = 0.0f;
    SOCKSEGMENT *segment_data = NULL;
    int inside;
    sock = &sock_sys->socks[sock_index];
    result->sock_index = -1;
    if (sock->valid == 0) {
        return 0.0f;
    }

    if ((sock->flags & SOCK_FLAG_NO_CD) == 0) {
        if (point->x < sock->min.x || point->x > sock->max.x || point->y < sock->min.y || point->y > sock->max.y ||
            point->z < sock->min.z || point->z > sock->max.z) {
            return 0.0f;
        }
    } else {
        if (point->x < sock->min.x || point->x > sock->max.x || point->z < sock->min.z || point->z > sock->max.z) {
            return 0.0f;
        }
    }

    if (sock->looped != 0) {
        segment_count = sock->length + 1;
    } else {
        segment_count = sock->length;
    }
    if (prior_segment == -1) {
        initial_segment = segment_count / 2;
    } else {
        initial_segment = prior_segment;
    }
    ascending_segment = initial_segment + 1;
    descending_segment = initial_segment - 1;
    direction = 0;
    exhausted_directions = 0;

    for (;;) {
        if (direction == 0) {
            segment = initial_segment;
        } else if (direction == 1) {
            segment = ascending_segment;
            ++ascending_segment;
        } else {
            segment = descending_segment;
            --descending_segment;
        }

        if (segment >= 0 && segment < segment_count) {
            next = segment + 1;
            if (next == segment_count && sock->looped != 0) {
                next = 0;
            }
            a0 = &((NUVEC *)sock->a->pts)[segment];
            b0 = &((NUVEC *)sock->b->pts)[segment];
            a1 = &((NUVEC *)sock->a->pts)[next];
            b1 = &((NUVEC *)sock->b->pts)[next];
            segment_data = &sock->segments[segment];
            inside = 0;
            if ((sock->flags & SOCK_FLAG_NO_CD) == 0) {
                c0 = &((NUVEC *)sock->c->pts)[segment];
                d0 = &((NUVEC *)sock->d->pts)[segment];
                c1 = &((NUVEC *)sock->c->pts)[next];
                d1 = &((NUVEC *)sock->d->pts)[next];
                if (point->x >= segment_data->min.x && point->x <= segment_data->max.x && point->y >= segment_data->min.y &&
                    point->y <= segment_data->max.y && point->z >= segment_data->min.z && point->z <= segment_data->max.z) {
                    if (SockOnOrOutsidePlane(point, a0, &segment_data->planes[0]) &&
                        SockOnOrOutsidePlane(point, a1, &segment_data->planes[1]) &&
                        SockOnOrOutsidePlane(point, b1, &segment_data->planes[2]) &&
                        SockOnOrOutsidePlane(point, c1, &segment_data->planes[3]) &&
                        SockOnOrOutsidePlane(point, d1, &segment_data->planes[4]) &&
                        SockOnOrOutsidePlane(point, b1, &segment_data->planes[5])) {
                        inside = 1;
                    }
                }
            } else if (point->x >= segment_data->min.x && point->x <= segment_data->max.x && point->z >= segment_data->min.z &&
                       point->z <= segment_data->max.z) {
                if (InsideLineXZ(point->x, point->z, b0->x, b0->z, a0->x, a0->z) &&
                    InsideLineXZ(point->x, point->z, a0->x, a0->z, a1->x, a1->z) &&
                    InsideLineXZ(point->x, point->z, a1->x, a1->z, b1->x, b1->z) &&
                    InsideLineXZ(point->x, point->z, b1->x, b1->z, b0->x, b0->z)) {
                    inside = 1;
                }
            }
            if (inside != 0) {
                result->sock_index = (signed char)sock_index;
                result->segment = (i16)segment;
                if ((sock->flags & SOCK_FLAG_NO_CD) == 0) {
                    result->ratio = RatioBetweenPlanes(point, a0, &segment_data->planes[0], c1, &segment_data->planes[5]);
                } else {
                    result->ratio = SockRatioBetweenEdgesXZ(point, b0, a0, b1, a1);
                }
                result->next_segment = (i16)next;
                SockSysPointAlongMID(sock, result, &temp_sockmidpos);
                distance_squared = NuVecDistSqr(point, &temp_sockmidpos, NULL);
                FillSockPosition(sock_sys, result);
                memcpy(TempSLoc, result, sizeof(TempSLoc));
                return distance_squared;
            }
        } else {
            exhausted_directions |= direction;
        }
        if (exhausted_directions == 3) {
            return 1000000.0f;
        }
        if (direction == 1) {
            direction = 2;
        } else {
            direction = 1;
        }
    }
}

void MoveSockPosition(SOCKSYS *system, SOCKPOSITION *source, float distance, SOCKPOSITION *result) {
    int direction;
    int length;
    NUVEC *from;
    NUVEC *to;
    SOCK *sock;
    NUVEC *point;

    *result = *source;
    if (system == NULL || result->sock_index == -1 || distance == 0.0f) {
        return;
    }

    if (distance > 0.0f) {
        direction = 1;
    } else {
        direction = 2;
        distance = -distance;
    }

    sock = &system->socks[result->sock_index];
    point = &result->midpoint;
    if (sock->looped != 0) {
        length = sock->length + 1;
    } else {
        length = sock->length;
    }
    for (;;) {
        NUVEC *target;
        float remaining;

        result->next_segment = (i16)(result->segment + 1);
        if (result->next_segment == length && sock->looped != 0) {
            result->next_segment = 0;
        }
        if (sock->mid != NULL) {
            from = &((NUVEC *)sock->mid->pts)[result->segment];
            to = &((NUVEC *)sock->mid->pts)[result->next_segment];
        } else {
            from = &sock->segments[result->segment].midpoint;
            to = &sock->segments[result->segment].next_midpoint;
        }
        target = direction == 1 ? to : from;
        remaining = NuVecDist(point, target, NULL);
        if (distance > remaining) {
            *point = *target;
            result->ratio = 0.0f;
            distance -= remaining;
            if (direction == 1) {
                if (sock->looped != 0) {
                    ++result->segment;
                    if (result->segment == length) {
                        result->segment = 0;
                    }
                } else {
                    if (result->segment >= length) {
                        break;
                    }
                    ++result->segment;
                }
            } else {
                if (sock->looped != 0) {
                    --result->segment;
                    if (result->segment == -1) {
                        result->segment = sock->length;
                    }
                } else {
                    if (result->segment <= 0) {
                        break;
                    }
                    --result->segment;
                }
            }
            continue;
        }
        if (remaining > 0.0f && distance > 0.0f) {
            float ratio;

            ratio = distance / remaining;
            point->x += (target->x - point->x) * ratio;
            point->y += (target->y - point->y) * ratio;
            point->z += (target->z - point->z) * ratio;
            if (sock->mid != NULL) {
                from = &((NUVEC *)sock->mid->pts)[result->segment];
                to = &((NUVEC *)sock->mid->pts)[result->next_segment];
            } else {
                from = &sock->segments[result->segment].midpoint;
                to = &sock->segments[result->segment].next_midpoint;
            }
            result->ratio = NuVecDist(from, point, NULL) / NuVecDist(from, to, NULL);
        } else {
            result->ratio = 0.0f;
        }
        break;
    }
    FillSockPosition(system, result);
    result->camera_position = temp_sockcampos;
}

void ComplexSockAngles(SOCKROT *angles) {
    SOCKPOSITION *positions;
    int count;
    NUVEC from;
    NUVEC to;
    NUVEC direction;
    NUVEC offset;
    float distance;
    float ratio;
    float projection;

    positions = TempSPosList;
    count = TempSPosCount;
    if (count > 0) {
        angles->x = positions[0].midpoint_rotation.x;
        angles->y = positions[0].midpoint_rotation.y;
        if (count > 1) {
            NUVEC midpoint;

            midpoint = positions[0].midpoint;
            {
                int i;

                for (i = 1; i < count; ++i) {
                    from = midpoint;
                    to = positions[i].midpoint;

                    NuVecSub(&direction, &to, &from);
                    distance = NuFsqrt(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
                    ratio = SockFdiv(1.0f, distance);
                    direction.x *= ratio;
                    direction.y *= ratio;
                    direction.z *= ratio;
                    NuVecSub(&offset, &temp_pos, &from);
                    projection = offset.x * direction.x + offset.y * direction.y + offset.z * direction.z;
                    if (projection > 0.0f) {
                        if (projection >= 1.0f) {
                            angles->x = positions[i].midpoint_rotation.x;
                            angles->y = positions[i].midpoint_rotation.y;
                            midpoint = to;
                        } else {
                            ratio = projection / distance;
                            {
                                int difference = positions[i].midpoint_rotation.x - angles->x;
                                if (difference > 0x8000) {
                                    difference -= 0x10000;
                                } else if (difference < -0x8000) {
                                    difference += 0x10000;
                                }
                                angles->x += difference * ratio;
                            }
                            {
                                int difference = positions[i].midpoint_rotation.y - angles->y;
                                if (difference > 0x8000) {
                                    difference -= 0x10000;
                                } else if (difference < -0x8000) {
                                    difference += 0x10000;
                                }
                                angles->y += difference * ratio;
                            }
                            midpoint.x += (to.x - midpoint.x) * ratio;
                            midpoint.y += (to.y - midpoint.y) * ratio;
                            midpoint.z += (to.z - midpoint.z) * ratio;
                        }
                    }
                }
            }
        }
    }
}

void SetSockPostion(SOCKSYS *system, SOCKPOSITION *position, int index, int segment, float fraction) {
    SOCK *sock;
    int length;

    position->sock_index = -1;
    if (system == NULL) {
        return;
    }
    if (index < 0 || index >= 32) {
        return;
    }
    sock = &system->socks[index];
    if (sock->looped != 0) {
        length = sock->length + 1;
        if (segment > length) {
            segment = 0;
        }
    } else {
        length = sock->length;
        if (segment > length) {
            segment = length;
        }
    }
    if (segment < 0) {
        segment = 0;
    }
    if (fraction < 0.0f) {
        fraction = 0.0f;
    } else if (fraction > 1.0f) {
        fraction = 1.0f;
    }
    position->sock_index = (signed char)index;
    position->segment = (i16)segment;
    position->ratio = fraction;
    position->next_segment = (i16)(segment + 1);
    if (position->next_segment == length && sock->looped != 0) {
        position->next_segment = 0;
    }
    position->candidate_count = 1;
    position->flags = 0;
    position->candidate_mask = 1u << index;
    FillSockPosition(system, position);
    position->camera_position = temp_sockcampos;
    SockSysPointAlongMID(sock, position, &position->midpoint);
}

void SetSockBit(SOCK *sock, int index) {
    sock->overlap_exclusion_mask[index / 32] |= 1 << (index & 31);
}

int SockBitSet(SOCK *sock, int index) {
    if (sock->overlap_exclusion_mask[index / 32] & (1 << (index & 31))) {
        return 1;
    }
    return 0;
}

float MidDistanceFromSockStart(SOCKSYS *system, SOCKPOSITION *position) {
    if (system != NULL && position->sock_index != -1) {
        SOCKSEGMENT *segment;

        segment = &system->socks[position->sock_index].segments[position->segment];
        return segment->distance_from_start + segment->length * position->ratio;
    }
    return 0.0f;
}

SOCK *FindSock(SOCKSYS *sys, char *name) {
    if (sys != NULL) {
        SOCK *sock = sys->socks;
        int index;
        for (index = 0; index < 32; ++index, ++sock) {
            if (sock->valid && NuStrICmp(name, sock->name) == 0) {
                return sock;
            }
        }
    }
    return NULL;
}

int SockSegmentsAhead(SOCK *sock, int segment, int *from_segment, int *to_segment) {
    int advanced = 0;
    int segments_ahead;
    if (sock->look_ahead_segments > 0) {
        *from_segment = segment;
        segments_ahead = sock->look_ahead_segments;
        if (sock->looped != 0) {
            for (; segments_ahead > 0; --segments_ahead) {
                ++*from_segment;
                if (*from_segment == sock->length + 1) {
                    *from_segment = 0;
                }
            }
            *to_segment = *from_segment + 1;
            if (*to_segment == sock->length + 1) {
                *to_segment = 0;
            }
            advanced = 1;
        } else {
            while (segments_ahead > 0 && *from_segment < sock->length - 1) {
                ++*from_segment;
                --segments_ahead;
                *to_segment = *from_segment + 1;
                advanced = 1;
            }
        }
    }
    return advanced;
}

float EnforceSockYLimits(float y, SOCKPOSITION *position, SOCKSYS *sock_sys) {
    if (sock_sys != NULL) {
        if (y < position->camera_position.y) {
            y = position->camera_position.y;
        } else if (sock_sys->socks[position->sock_index].mid != NULL && y > position->midpoint.y) {
            y = position->midpoint.y;
        }
    }
    return y;
}

/* Reads a number at the start of a string; returns how many characters it took (0 if it is not one). */
static int IntFromString(char *txt, int *value) {
    char buf[32];
    int i;

    for (i = 0; (txt[i] >= '0' && txt[i] <= '9') || (i == 0 && txt[0] == '-'); i++) {
        buf[i] = txt[i];
    }
    if (i == 0) {
        return 0;
    }
    buf[i] = 0;
    *value = NuAToI(buf);
    return i;
}

static int FloatFromString(char *txt, float *value) {
    char buf[32];
    int i;
    int point;

    i = 0;
    point = 0;
    for (; (txt[i] >= '0' && txt[i] <= '9') || (txt[i] == '.' && point == 0) || (i == 0 && txt[0] == '-'); i++) {
        if (txt[i] == '.') {
            point = 1;
        }
        buf[i] = txt[i];
    }
    if (i == 0) {
        return 0;
    }
    buf[i] = 0;
    *value = NuAToF(buf);
    return i;
}

/* Finds a setting by its name in a config text and reads the number after it. */
static int GetSettingI(char *config, char *name, int *value) {
    char *found;
    int number;

    found = NuStrIStr(config, name);
    if (found != NULL) {
        found += NuStrLen(name);
        if (IntFromString(found, &number) != 0) {
            *value = number;
        }
        return 1;
    }
    return 0;
}

static int GetSettingF(char *config, char *name, float *value) {
    char *found;
    float number;

    found = NuStrIStr(config, name);
    if (found != NULL) {
        found += NuStrLen(name);
        if (FloatFromString(found, &number) != 0) {
            *value = number;
        }
        return 1;
    }
    return 0;
}

/* Copies the letters, digits and underscores up to a closing quote; returns how many. */
static int ExtractConfigString(char *from, char *to, int max) {
    int i;

    for (i = 0; i < max; i++) {
        if (from[i] == '"') {
            break;
        }
        if (!((from[i] >= 'a' && from[i] <= 'z') || (from[i] >= 'A' && from[i] <= 'Z') || (from[i] >= '0' && from[i] <= '9') ||
              from[i] == '_')) {
            break;
        }
        to[i] = from[i];
    }
    to[i] = 0;
    return i;
}

static void SockParCircuit(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->looped = 1;
}

static void SockParCurSpeed(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->current_speed = NuFParGetFloat(parser);
}

static void SockParMidRangeInner(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->mid_force_inner_radius = NuFParGetFloat(parser);
}

static void SockParMidRangeOuter(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    float radius = NuFParGetFloat(parser);
    if (radius >= 0.0f && radius > sock->mid_force_inner_radius) {
        sock->mid_force_outer_radius = radius;
    } else {
        sock->mid_force_outer_radius = sock->mid_force_inner_radius;
    }
}

static void SockParMidforceYscale(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->look_scale = NuFParGetFloat(parser);
}

static void SockParMidforce(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    NuFParGetWord(parser);
    if (NuStrIStr(parser->wbuff, "y") != NULL) {
        sock->flags |= SOCK_FLAG_MID_FORCE_Y;
    } else if (NuStrIStr(parser->wbuff, "xy") != NULL) {
        sock->flags |= SOCK_FLAG_MID_FORCE_XZ;
    } else if (NuStrIStr(parser->wbuff, "xyz") != NULL) {
        sock->flags |= SOCK_FLAG_MID_FORCE_XZ;
        sock->flags ^= SOCK_FLAG_MID_FORCE_XZ;
    }
}

static void SockParMidForceDown(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->flags |= SOCK_FLAG_MID_FORCE_DOWN;
}

static void SockParCamScaleLateral(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->flags |= SOCK_FLAG_SCALE_LATERAL_OFFSET;
}

static void SockParCamLookRatio(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;
    float ratio;

    ratio = NuFParGetFloat(parser);
    if (ratio < 0.0f) {
        ratio = 0.0f;
    } else if (ratio > 1.0f) {
        ratio = 1.0f;
    }
    sock->look_width = ratio;
    sock->look_height = ratio;
    sock->look_ratio_xz = ratio;
    sock->look_ratio_y = ratio;
}

static void SockParCamLockRatioY(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;
    float ratio;

    ratio = NuFParGetFloat(parser);
    if (ratio < 0.0f) {
        ratio = 0.0f;
    } else if (ratio > 1.0f) {
        ratio = 1.0f;
    }
    sock->look_height = ratio;
    sock->look_ratio_y = ratio;
}

static void SockParCamPosSeek(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->cam_pos_seek = SockFabs(NuFParGetFloat(parser));
}

static void SockParCamAngSeek(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->cam_angle_seek = SockFabs(NuFParGetFloat(parser));
}

static void SockParCamSegAhead(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->look_ahead_segments = (u8)(NuFParGetInt(parser));
}

static void SockParCamLateralRatio(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    const float ratio = NuFParGetFloat(parser);
    sock->camera_local_x_ratio = ratio;
    sock->camera_lateral_ratio = ratio;
}

static void SockParCamVerticalRatio(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->camera_vertical_ratio = NuFParGetFloat(parser);
}

static void SockParCamXOffset(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->camera_arena_offset.x = NuFParGetFloat(parser);
}

static void SockParCamYOffset(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->camera_arena_offset.y = NuFParGetFloat(parser);
}

static void SockParCamZOffset(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->camera_arena_offset.z = NuFParGetFloat(parser);
}

static void SockParCamRailOffset(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->camera_rail_offset = NuFParGetFloat(parser);
}

static void SockParOffsetBlendRatio(NUFPAR *parser, void *context) {
    SOCKPAR_CONTEXT *ctx = context;
    int index = ctx->index;

    ctx->sock->camera_arena_blend.x = ctx->sock_sys->socks[index].camera_arena_blend.y = ctx->sock_sys->socks[index].camera_arena_blend.z =
        NuFParGetFloat(parser);
}

static void SockParOffsetBlendXRatio(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->camera_arena_blend.x = NuFParGetFloat(parser);
}

static void SockParOffsetBlendYRatio(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->camera_arena_blend.y = NuFParGetFloat(parser);
}

static void SockParOffsetBlendZRatio(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->camera_arena_blend.z = NuFParGetFloat(parser);
}

static void SockParCamDistToTargetXZ(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->camera_distance_to_target = NuFParGetFloat(parser);
    sock->flags |= SOCK_FLAG_CAMERA_DISTANCE_XZ;
}

static void SockParCamDistToTarget(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->camera_distance_to_target = NuFParGetFloat(parser);
}

static void SockParCamDistRatio(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->camera_pullback_ratio = NuFParGetFloat(parser);
}

static void SockParYLimits(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->flags |= SOCK_FLAG_CLAMP_TARGET_Y;
}

static void SockParMoveAngle(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    int angle;
    sock->flags |= SOCK_FLAG_MOVE_ANGLE;
    angle = NuFParGetInt(parser) % 360;
    angle <<= 16;
    sock->input_yaw = (u16)(angle / 360);
}

static void SockParCamBehind(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    const float ratio = NuFParGetFloat(parser);
    sock->flags |= SOCK_FLAG_PROJECT_CAMERA_FROM_PLAYER;
    sock->camera_local_x_ratio = ratio;
    sock->camera_vertical_ratio = ratio;
    sock->camera_lateral_ratio = ratio;
}

static void SockParCamBlendTime(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->overlap_blend_ratio = NuFParGetFloat(parser);
}

static void SockParCam1Zoom(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->single_player_pullback = NuFParGetFloat(parser);
}

static void SockParPullbackRatio(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->two_player_pullback = NuFParGetFloat(parser);
}

static void SockParPullbackRatioXZ(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->two_player_pullback = NuFParGetFloat(parser);
    sock->flags |= SOCK_FLAG_TWO_PLAYER_PLANAR_PULLBACK;
}

static void SockParPlayerDrift(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->flags |= SOCK_FLAG_PLAYER_DRIFT;
}

static void SockParCamHeightAboveTerrain(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->camera_height_above_ground = NuFParGetFloat(parser);
}

static void SockParCamShake(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->camera_shake = NuFParGetFloat(parser);
}

static void SockParMisc1(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->flags |= SOCK_FLAG_MISC_1;
}

static void SockParMisc2(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->flags |= SOCK_FLAG_MISC_2;
}

static void SockParIgnore(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    NuFParGetWord(parser);
    while (parser->wbuff[0] != 0 && parser->wbuff[0] != ';') {
        SetSockBit(sock, NuAToI(parser->wbuff));
        NuFParGetWord(parser);
    }
}

static void SockParTurnOff(NUFPAR *parser, void *context) {
    SOCK *sock = ((SOCKPAR_CONTEXT *)context)->sock;

    sock->flags |= SOCK_FLAG_TURN_OFF;
}

/* Reads the sock blocks (sock_start=N ... sock_end) of a level's config text. `types` maps the words that set a
 * sock's type. */
int SockSysConfigure(SOCKSYS *sock_sys, char *config, SOCKTYPENAME *types, VARIPTR *buf, VARIPTR *buf_end, NUGSCN *gscn) {
    float value;
    int number;
    SOCK *sock;
    char old;
    int index;
    char *end;
    char *next;
    char *txt;
    char *found;
    int count;
    int len;
    NUHSPECIAL special;
    int list[32];
    char start[16];
    char word[64];
    char stop[16];
    char key[64];

    if (sock_sys != NULL && config != NULL) {
        NuStrCpy(start, "sock_start=");
        NuStrCpy(stop, "sock_end");
        config = NuStrIStr(config, start);
        while (config != NULL) {
            txt = NuStrLen(start) + config;
            next = NuStrIStr(txt, start);
            end = NuStrIStr(txt, stop);
            if (end != NULL && (next == NULL || next >= end) && (len = IntFromString(txt, &index)) != 0 && index >= 0 && index < 32) {
                sock = &sock_sys->socks[index];
                txt += len;
                old = *end;
                *end = 0;
                if (types != NULL) {
                    found = NULL;
                    number = 0;
                    while (found == NULL && types[number].name != NULL) {
                        found = NuStrIStr(txt, types[number].name);
                        if (found != NULL) {
                            sock->type = types[number].value;
                        } else {
                            number++;
                        }
                    }
                }
                if (NuStrIStr(txt, "circuit") != NULL) {
                    sock->looped = 1;
                }
                if (GetSettingF(txt, "current_speed=", &value)) {
                    sock->current_speed = value;
                }
                if (GetSettingF(txt, "mid_range_inner=", &value) && value >= 0.0f) {
                    sock->mid_force_inner_radius = value;
                }
                if (GetSettingF(txt, "mid_range_outer=", &value)) {
                    if (value >= 0.0f && value > sock->mid_force_inner_radius) {
                        sock->mid_force_outer_radius = value;
                    } else {
                        sock->mid_force_outer_radius = sock->mid_force_inner_radius;
                    }
                }
                if (GetSettingF(txt, "mid_force_yscale=", &value) && value > 0.0f) {
                    sock->look_scale = value;
                }
                if (NuStrIStr(txt, "mid_force=y") != NULL) {
                    sock->flags |= SOCK_FLAG_MID_FORCE_Y;
                } else if (NuStrIStr(txt, "mid_force=xz") != NULL) {
                    sock->flags |= SOCK_FLAG_MID_FORCE_XZ;
                } else if (NuStrIStr(txt, "mid_force=xyz") != NULL) {
                    sock->flags |= SOCK_FLAG_MID_FORCE_XZ;
                    sock->flags ^= SOCK_FLAG_MID_FORCE_XZ;
                }
                if (NuStrIStr(txt, "mid_force_down") != NULL) {
                    sock->flags |= SOCK_FLAG_MID_FORCE_DOWN;
                }
                if (NuStrIStr(txt, "cam_scale_lateral") != NULL) {
                    sock->flags |= SOCK_FLAG_SCALE_LATERAL_OFFSET;
                }
                if (GetSettingF(txt, "cam_look_ratio=", &value)) {
                    if (value < 0.0f) {
                        value = 0.0f;
                    }
                    sock->look_width = value;
                    sock->look_height = value;
                    sock->look_ratio_xz = value;
                    sock->look_ratio_y = value;
                }
                if (GetSettingF(txt, "cam_look_ratio_y=", &value)) {
                    if (value < 0.0f) {
                        value = 0.0f;
                    }
                    sock->look_height = value;
                    sock->look_ratio_y = value;
                }
                if (GetSettingF(txt, "campos_seek=", &value)) {
                    sock->cam_pos_seek = SockFabs(value);
                }
                if (GetSettingF(txt, "camang_seek=", &value)) {
                    sock->cam_angle_seek = SockFabs(value);
                }
                if (GetSettingI(txt, "cam_segments_ahead=", &number) && number > 0) {
                    sock->look_ahead_segments = number;
                }
                if (GetSettingF(txt, "cam_lateral_ratio=", &value)) {
                    sock->camera_local_x_ratio = value;
                    sock->camera_lateral_ratio = value;
                }
                if (GetSettingF(txt, "cam_vertical_ratio=", &value)) {
                    sock->camera_vertical_ratio = value;
                }
                if (GetSettingF(txt, "cam_x_offset=", &value)) {
                    sock->camera_arena_offset.x = value;
                }
                if (GetSettingF(txt, "cam_y_offset=", &value)) {
                    sock->camera_arena_offset.y = value;
                }
                if (GetSettingF(txt, "cam_z_offset=", &value)) {
                    sock->camera_arena_offset.z = value;
                }
                if (GetSettingF(txt, "cam_rail_offset=", &value)) {
                    sock->camera_rail_offset = value;
                }
                if (GetSettingF(txt, "cam_arena_offset=", &value)) {
                    sock->camera_rail_offset = value;
                }
                if (GetSettingF(txt, "offset_blend_ratio=", &value) && value > 0.0f) {
                    sock->camera_arena_blend.x = sock_sys->socks[index].camera_arena_blend.y = sock_sys->socks[index].camera_arena_blend.z =
                        value;
                }
                if (GetSettingF(txt, "offset_blend_x_ratio=", &value) && value > 0.0f) {
                    sock->camera_arena_blend.x = value;
                }
                if (GetSettingF(txt, "offset_blend_y_ratio=", &value) && value > 0.0f) {
                    sock->camera_arena_blend.y = value;
                }
                if (GetSettingF(txt, "offset_blend_z_ratio=", &value) && value > 0.0f) {
                    sock->camera_arena_blend.z = value;
                }
                if (GetSettingF(txt, "cam_dist_to_target_xz=", &value)) {
                    sock->camera_distance_to_target = value;
                    sock->flags |= SOCK_FLAG_CAMERA_DISTANCE_XZ;
                } else if (GetSettingF(txt, "cam_dist_to_target=", &value)) {
                    sock->camera_distance_to_target = value;
                }
                if (GetSettingF(txt, "cam_dist_ratio=", &value)) {
                    sock->camera_pullback_ratio = value;
                }
                NuStrCpy(key, "ignore_socks=");
                found = NuStrIStr(txt, key);
                if (found != NULL) {
                    found = NuStrLen(key) + found;
                    for (count = 0; count < 32;) {
                        len = IntFromString(found, &list[count]);
                        if (len == 0) {
                            break;
                        }
                        found += len;
                        count++;
                        if (*found != ',') {
                            break;
                        }
                        found++;
                    }
                    for (number = 0; number < count; number++) {
                        if (list[number] >= 0 && list[number] < 32 && list[number] != index) {
                            SetSockBit(sock, list[number]);
                        }
                    }
                }
                if (NuStrIStr(txt, "y_limits") != NULL) {
                    sock->flags |= SOCK_FLAG_CLAMP_TARGET_Y;
                }
                if (NuStrIStr(txt, "turn_off") != NULL) {
                    sock->flags |= SOCK_FLAG_TURN_OFF;
                }
                NuStrCpy(key, "name=\"");
                sock->name[0] = 0;
                found = NuStrIStr(txt, key);
                if (found != NULL) {
                    found += NuStrLen(key);
                    number = ExtractConfigString(found, word, 15);
                    if (number > 0) {
                        NuStrCpy(sock->name, word);
                    }
                }
                if (GetSettingI(txt, "move_angle=", &number)) {
                    sock->flags |= SOCK_FLAG_MOVE_ANGLE;
                    sock->input_yaw = (number % 360 << 16) / 360;
                }
                if (GetSettingF(txt, "cam_behind_setting=", &value)) {
                    sock->flags |= SOCK_FLAG_PROJECT_CAMERA_FROM_PLAYER;
                    sock->camera_local_x_ratio = value;
                    sock->camera_vertical_ratio = value;
                    sock->camera_lateral_ratio = value;
                }
                if (GetSettingF(txt, "cam_blend_time=", &value)) {
                    sock->overlap_blend_ratio = value;
                }
                if (GetSettingF(txt, "cam_1player_zoom=", &value) && value > 0.0f) {
                    sock->single_player_pullback = value;
                }
                if (GetSettingF(txt, "cam_pullback_ratio=", &value)) {
                    sock->two_player_pullback = value;
                } else if (GetSettingF(txt, "cam_pullback_ratio_xz=", &value)) {
                    sock->two_player_pullback = value;
                    sock->flags |= SOCK_FLAG_TWO_PLAYER_PLANAR_PULLBACK;
                }
                if (NuStrIStr(txt, "player_drift") != NULL) {
                    sock->flags |= SOCK_FLAG_PLAYER_DRIFT;
                }
                if (GetSettingF(txt, "cam_height_above_terrain=", &value) && value > 0.0f) {
                    sock->camera_height_above_ground = value;
                }
                if (GetSettingF(txt, "cam_shake=", &value)) {
                    sock->camera_shake = value;
                }
                if (NuStrIStr(txt, "set_misc_1") != NULL) {
                    sock->flags |= SOCK_FLAG_MISC_1;
                }
                if (NuStrIStr(txt, "set_misc_2") != NULL) {
                    sock->flags |= SOCK_FLAG_MISC_2;
                }
                if (buf != NULL && buf_end != NULL && gscn != NULL) {
                    buf->intaddr = (buf->intaddr + 3) & ~3u;
                    sock->objects = buf->voidptr;
                    NuStrCpy(key, "obj=\"");
                    len = NuStrLen(key);
                    found = NuStrIStr(txt, key);
                    while (found != NULL) {
                        found += len;
                        number = ExtractConfigString(found, word, 63);
                        if (number > 0) {
                            if (NuSpecialFind(gscn, &special, word, 1) != 0) {
                                sock->objects[sock->object_count] = special;
                                sock->object_count++;
                            }
                            found += number + 1;
                        }
                        found = NuStrIStr(found, key);
                    }
                    if (sock->object_count > 0) {
                        buf->intaddr += sock->object_count * sizeof(NUHSPECIAL);
                    } else {
                        sock->objects = NULL;
                    }
                }
                *end = old;
                config = end + NuStrLen(stop);
            } else {
                config += NuStrLen(start);
            }
            config = NuStrIStr(config, start);
        }
    }
    return 0;
}

/* Reads one sock's block of a config file, up to its sock_end. */
void SockSysConfigureNuFPar(NUFPAR *parser, void *data) {
    SOCKPAR_CONTEXT *context;

    context = data;
    if (context->sock_sys == NULL) {
        return;
    }
    if (parser == NULL) {
        return;
    }
    context->index = NuFParGetInt(parser);
    if (context->index < 0 || context->index >= 0x20) {
        return;
    }
    context->sock = &context->sock_sys->socks[context->index];
    NuFParPushComCTX(parser, SockSys_ConfigKeywords);
    while (NuStrICmp(parser->lbuff, "sock_end") != 0) {
        if (NuFParGetWord(parser) != 0) {
            NuFParInterpretWordCTX(parser, context);
        }
        if (NuFParGetLine(parser) == 0) {
            return;
        }
    }
    NuFParPopCom(parser);
}

void PerspectMidPoint(NUVEC *result, NUVEC *first, NUVEC *second, NUVEC *camera_position) {
    float distance[2];
    float ratio;

    distance[0] = NuVecDist(camera_position, first, NULL);
    distance[1] = NuVecDist(camera_position, second, NULL);
    ratio = distance[0] / (distance[0] + distance[1]);
    result->x = (second->x - first->x) * ratio + first->x;
    result->y = (second->y - first->y) * ratio + first->y;
    result->z = (second->z - first->z) * ratio + first->z;
}

void SockOn(SOCKSYS *sys, int index) {
    if (sys != NULL && index >= 0 && index < 0x20 && (sys->socks[index].flags & SOCK_FLAG_TURN_OFF) != 0) {
        sys->socks[index].flags &= ~SOCK_FLAG_TURN_OFF;
    }
}

void SockOff(SOCKSYS *sys, int index) {
    if (sys != NULL && index >= 0 && index < 0x20 && (sys->socks[index].flags & SOCK_FLAG_TURN_OFF) == 0) {
        sys->socks[index].flags |= SOCK_FLAG_TURN_OFF;
    }
}

void SockSysGenerateData(SOCKSYS *sock_sys, VARIPTR *buf, VARIPTR buf_end) {
    SOCK *sock;
    int sock_index;

    if (sock_sys == NULL) {
        return;
    }

    sock = sock_sys->socks;
    for (sock_index = 0; sock_index < 0x20; ++sock_index, ++sock) {
        SOCKSEGMENT *segment;
        int segment_index;
        float distance_from_start;

        if (sock->valid == 0) {
            continue;
        }

        if (buf->intaddr + sock->cam->len * sizeof(SOCKROT) >= buf_end.intaddr) {
            return;
        }
        sock->cam_rotations = buf->voidptr;
        buf->voidptr = SockRailAngles(sock, sock->cam, sock->cam_rotations);

        if (buf->intaddr + sock->cam->len * sizeof(SOCKROT) >= buf_end.intaddr) {
            return;
        }
        sock->mid_rotations = buf->voidptr;
        buf->voidptr = SockRailAngles(sock, sock->mid, sock->mid_rotations);

        if (buf->intaddr + sock->cam->len * sizeof(SOCKSEGMENT) >= buf_end.intaddr) {
            return;
        }
        sock->segments = buf->voidptr;
        segment = sock->segments;
        distance_from_start = 0.0f;
        for (segment_index = 0; segment_index < sock->cam->len; ++segment_index, ++segment) {
            int next = (segment_index + 1) % sock->cam->len;

            if ((sock->flags & SOCK_FLAG_NO_CD) == 0) {
                NuVecSurfaceNormal(&segment->planes[0], &((NUVEC *)sock->a->pts)[segment_index], &((NUVEC *)sock->b->pts)[segment_index],
                                   &((NUVEC *)sock->d->pts)[segment_index]);
                NuVecSurfaceNormal(&segment->planes[1], &((NUVEC *)sock->a->pts)[next], &((NUVEC *)sock->b->pts)[next],
                                   &((NUVEC *)sock->b->pts)[segment_index]);
                NuVecSurfaceNormal(&segment->planes[2], &((NUVEC *)sock->b->pts)[next], &((NUVEC *)sock->c->pts)[next],
                                   &((NUVEC *)sock->c->pts)[segment_index]);
                NuVecSurfaceNormal(&segment->planes[3], &((NUVEC *)sock->c->pts)[next], &((NUVEC *)sock->d->pts)[next],
                                   &((NUVEC *)sock->d->pts)[segment_index]);
                NuVecSurfaceNormal(&segment->planes[4], &((NUVEC *)sock->d->pts)[next], &((NUVEC *)sock->a->pts)[next],
                                   &((NUVEC *)sock->a->pts)[segment_index]);
                NuVecSurfaceNormal(&segment->planes[5], &((NUVEC *)sock->b->pts)[next], &((NUVEC *)sock->a->pts)[next],
                                   &((NUVEC *)sock->c->pts)[next]);
                NuVecAdd(&segment->midpoint, &((NUVEC *)sock->a->pts)[segment_index], &((NUVEC *)sock->b->pts)[segment_index]);
                NuVecAdd(&segment->midpoint, &segment->midpoint, &((NUVEC *)sock->c->pts)[segment_index]);
                NuVecAdd(&segment->midpoint, &segment->midpoint, &((NUVEC *)sock->d->pts)[segment_index]);
                NuVecScale(&segment->midpoint, &segment->midpoint, 0.25f);
                NuVecAdd(&segment->next_midpoint, &((NUVEC *)sock->a->pts)[next], &((NUVEC *)sock->b->pts)[next]);
                NuVecAdd(&segment->next_midpoint, &segment->next_midpoint, &((NUVEC *)sock->c->pts)[next]);
                NuVecAdd(&segment->next_midpoint, &segment->next_midpoint, &((NUVEC *)sock->d->pts)[next]);
                NuVecScale(&segment->next_midpoint, &segment->next_midpoint, 0.25f);
                segment->max = ((NUVEC *)sock->a->pts)[segment_index];
                segment->min = segment->max;
                AdjustMinMaxBox(&((NUVEC *)sock->b->pts)[segment_index], &segment->min, &segment->max);
                AdjustMinMaxBox(&((NUVEC *)sock->c->pts)[segment_index], &segment->min, &segment->max);
                AdjustMinMaxBox(&((NUVEC *)sock->d->pts)[segment_index], &segment->min, &segment->max);
                AdjustMinMaxBox(&((NUVEC *)sock->a->pts)[next], &segment->min, &segment->max);
                AdjustMinMaxBox(&((NUVEC *)sock->b->pts)[next], &segment->min, &segment->max);
                AdjustMinMaxBox(&((NUVEC *)sock->c->pts)[next], &segment->min, &segment->max);
                AdjustMinMaxBox(&((NUVEC *)sock->d->pts)[next], &segment->min, &segment->max);
            } else {
                NuVecAdd(&segment->midpoint, &((NUVEC *)sock->a->pts)[segment_index], &((NUVEC *)sock->b->pts)[segment_index]);
                NuVecScale(&segment->midpoint, &segment->midpoint, 0.5f);
                NuVecAdd(&segment->next_midpoint, &((NUVEC *)sock->a->pts)[next], &((NUVEC *)sock->b->pts)[next]);
                NuVecScale(&segment->next_midpoint, &segment->next_midpoint, 0.5f);
                segment->max = ((NUVEC *)sock->a->pts)[segment_index];
                segment->min = segment->max;
                AdjustMinMaxBox(&((NUVEC *)sock->b->pts)[segment_index], &segment->min, &segment->max);
                AdjustMinMaxBox(&((NUVEC *)sock->a->pts)[next], &segment->min, &segment->max);
                AdjustMinMaxBox(&((NUVEC *)sock->b->pts)[next], &segment->min, &segment->max);
            }

            if (sock->mid != NULL) {
                segment->length = NuVecDist(&((NUVEC *)sock->mid->pts)[segment_index], &((NUVEC *)sock->mid->pts)[next], NULL);
            } else {
                segment->length = NuVecDist(&sock->segments[segment_index].midpoint, &sock->segments[segment_index].next_midpoint, NULL);
            }
            segment->distance_from_start = distance_from_start;
            distance_from_start += segment->length;
        }

        if (sock->mid != NULL) {
            sock->loop_length = SockSplineLength(sock->mid, sock->looped);
        } else {
            int segment_count;

            sock->loop_length = 0.0f;
            segment_count = sock->length;
            if (sock->looped != 0) {
                ++segment_count;
            }
            for (segment_index = 0; segment_index < segment_count; ++segment_index) {
                sock->loop_length += NuVecDist(&sock->segments[segment_index].midpoint, &sock->segments[segment_index].next_midpoint, NULL);
            }
        }
        buf->voidptr = segment;
    }

    buf->intaddr = (buf->intaddr + 15) & ~15u;
    sock = sock_sys->socks;
    for (sock_index = 0; sock_index < 0x20; ++sock_index, ++sock) {
        SOCK *other;
        int other_index;

        if (sock->valid == 0) {
            continue;
        }
        other = sock_sys->socks;
        for (other_index = 0; other_index < 0x20; ++other, ++other_index) {
            int ignore_y;
            int segment_count;
            int other_segment_count;
            int segment;
            int overlap;

            if (other_index == sock_index || other->valid == 0) {
                continue;
            }
            if ((sock->flags & SOCK_FLAG_NO_CD) != 0 || (other->flags & SOCK_FLAG_NO_CD) != 0) {
                ignore_y = 1;
            } else {
                ignore_y = 0;
            }
            if (sock->max.x < other->min.x || sock->min.x > other->max.x || sock->max.z < other->min.z || sock->min.z > other->max.z ||
                (!ignore_y && (sock->max.y < other->min.y || sock->min.y > other->max.y))) {
                SetSockBit(sock, other_index);
            } else {
                segment_count = sock->length;
                if (sock->looped != 0) {
                    ++segment_count;
                }
                other_segment_count = other->length;
                if (other->looped != 0) {
                    ++other_segment_count;
                }
                overlap = 0;
                for (segment = 0; segment < segment_count; ++segment) {
                    int other_segment;

                    for (other_segment = 0; other_segment < other_segment_count; ++other_segment) {
                        if (sock->segments[segment].max.x >= other->segments[other_segment].min.x &&
                            sock->segments[segment].min.x <= other->segments[other_segment].max.x &&
                            sock->segments[segment].max.z >= other->segments[other_segment].min.z &&
                            sock->segments[segment].min.z <= other->segments[other_segment].max.z &&
                            (ignore_y || (sock->segments[segment].max.y >= other->segments[other_segment].min.y &&
                                          sock->segments[segment].min.y <= other->segments[other_segment].max.y))) {
                            overlap = 1;
                            break;
                        }
                    }
                    if (overlap) {
                        break;
                    }
                }
                if (!overlap) {
                    SetSockBit(sock, other_index);
                }
            }
        }
    }
}

void ComplexSockPosition(SOCKSYS *sock_sys, NUVEC *position, int prior_sock, int prior_segment, SOCKPOSITION *result) {
    float best_distance;
    SOCKPOSITION *best;
    int checked;
    int candidate_count;
    int sockets_to_check;
    int forced_sock;
    unsigned int candidate_mask;
    int fallback_search;
    int excluded_socket_seen;
    int original_prior_sock;
    SOCKPOSITION *positions;
    float distance;

    fallback_search = 0;
    if (sock_sys == NULL) {
        result->sock_index = -1;
        result->segment = -1;
        result->flags = 0;
        return;
    }

    original_prior_sock = prior_sock;
    forced_sock = complexsockposition_forcesock;
    complexsockposition_forcesock = -1;
    positions = TempSPosList;
    memset(positions, 0, sizeof(TempSPosList));
    candidate_count = 0;
    best = NULL;
    best_distance = 1000000.0f;
    temp_pos = *position;

    sockets_to_check = 0x20;
    if (forced_sock != -1) {
        prior_sock = forced_sock;
        prior_segment = -1;
        sockets_to_check = 1;
    }
    if (prior_sock == -1) {
        prior_sock = 0;
        prior_segment = -1;
    }

retry:
    candidate_mask = 0;
    excluded_socket_seen = 0;

    for (checked = 0; checked < sockets_to_check; ++checked) {
        if ((sock_sys->socks[prior_sock].flags & SOCK_FLAG_TURN_OFF) == 0) {
            if (forced_sock == -1 && !fallback_search && original_prior_sock != -1 && prior_sock != original_prior_sock &&
                SockBitSet(&sock_sys->socks[original_prior_sock], prior_sock)) {
                excluded_socket_seen = 1;
            } else {
                distance = BestSockPosition(sock_sys, position, &positions[candidate_count], prior_sock, prior_segment);
                if (positions[candidate_count].sock_index != -1) {
                    positions[candidate_count].midpoint = temp_sockmidpos;
                    positions[candidate_count].camera_position = temp_sockcampos;
                    if (best == NULL || distance < best_distance) {
                        best = &positions[candidate_count];
                        best_distance = distance;
                    }
                    candidate_mask |= 1U << prior_sock;
                    ++candidate_count;
                    if (candidate_count == 4) {
                        break;
                    }
                }
            }
        }
        prior_sock = (prior_sock + 1) % 0x20;
        prior_segment = -1;
    }

    if (best != NULL) {
        *result = *best;
        result->candidate_mask = candidate_mask;
        result->flags = 0;
        if (fallback_search) {
            result->flags |= 1;
        }
    } else if (excluded_socket_seen) {
        fallback_search = 1;
        prior_sock = 0;
        prior_segment = -1;
        forced_sock = -1;
        candidate_count = 0;
        sockets_to_check = 0x20;
        goto retry;
    } else {
        result->sock_index = -1;
        result->segment = -1;
        result->flags = 0;
    }
    result->candidate_count = (signed char)candidate_count;
    TempBestSPos = best;
    TempSPosCount = candidate_count;
    memcpy(TempSLoc, result, sizeof(TempSLoc));
}

int SockSysCamera(SOCKSYS *sock_sys, NUVEC *fallback_camera_position, int socket_changed, NUVEC *player_camera_positions,
                  NUVEC *player_positions, int player_count, SOCKPOSITION *camera_socket_position, NUVEC *camera_position,
                  NUVEC *camera_target, float *overlap_blend, float *position_seek, float *angle_seek, float *camera_shake,
                  float *separation_scale) {
    NUVEC average_camera_position;
    NUVEC average_player_position;
    NUVEC accumulated_target;
    NUVEC candidate_camera;
    NUVEC look_position;
    NUVEC displacement;
    NUVEC local_right;
    NUVEC local_x;
    NUVEC local_y;
    int i;
    float magnitude;
    float side;
    float half_width;
    float height_sum;
    float pair_offset;
    float working_scale;
    float two_player_pullback;
    float single_player_pullback;
    float camera_height_above_ground;
    int contributing_sockets;
    SOCKPOSITION *candidate;
    SOCK *sock;
    float projection_x;
    float projection_y;
    float lateral_ratio;
    int have_limit;
    u16 pitch;
    u16 yaw;
    NUVEC scratch;
    int player;
    float rounded_player_count;

    scratch.x = 0.0f;
    scratch.y = 0.0f;
    scratch.z = 0.0f;
    if (sock_sys == NULL) {
        return 0;
    }

    average_camera_position.x = average_camera_position.y = average_camera_position.z = 0.0f;
    average_player_position.x = average_player_position.y = average_player_position.z = 0.0f;
    for (player = 0; player < player_count; ++player) {
        NuVecAdd(&average_camera_position, &average_camera_position, &player_camera_positions[player]);
        NuVecAdd(&average_player_position, &average_player_position, &player_positions[player]);
    }
    rounded_player_count = (float)player_count;
    working_scale = 1.0f / rounded_player_count;
    NuVecScale(&average_camera_position, &average_camera_position, working_scale);
    NuVecScale(&average_player_position, &average_player_position, working_scale);

    if (player_count == 2 && socket_changed == 0) {
        PerspectMidPoint(camera_target, &player_camera_positions[0], &player_camera_positions[1], fallback_camera_position);
    } else {
        *camera_target = average_camera_position;
    }

    ComplexSockPosition(sock_sys, &average_camera_position, camera_socket_position->sock_index, camera_socket_position->segment,
                        camera_socket_position);
    if (camera_socket_position->sock_index == -1) {
        *camera_position = *fallback_camera_position;
        return 0;
    }

    camera_position->x = camera_position->y = camera_position->z = 0.0f;
    accumulated_target.x = accumulated_target.y = accumulated_target.z = 0.0f;
    contributing_sockets = 0;
    if (overlap_blend != NULL) {
        *overlap_blend = 0.0f;
    }
    if (position_seek != NULL) {
        *position_seek = 0.0f;
    }
    if (angle_seek != NULL) {
        *angle_seek = 0.0f;
    }
    if (camera_shake != NULL) {
        *camera_shake = 0.0f;
    }
    if (separation_scale != NULL) {
        *separation_scale = 0.0f;
    }

    single_player_pullback = 0.0f;
    two_player_pullback = 0.0f;
    camera_height_above_ground = 0.0f;
    for (i = 0; i < TempSPosCount; ++i) {
        candidate = &TempSPosList[i];
        if (socket_changed == 0 || candidate->sock_index == camera_socket_position->sock_index ||
            SockBitSet(&sock_sys->socks[camera_socket_position->sock_index], candidate->sock_index) == 0) {
            sock = &sock_sys->socks[candidate->sock_index];

            if ((sock->flags & SOCK_FLAG_PROJECT_CAMERA_FROM_PLAYER) != 0) {
                local_x.x = 1.0f;
                local_x.y = 0.0f;
                local_x.z = 0.0f;
                local_y.x = 0.0f;
                local_y.y = 1.0f;
                local_y.z = 0.0f;
                NuVecSub(&scratch, &average_camera_position, &candidate->midpoint);
                NuVecRotateX(&local_x, &local_x, candidate->camera_rotation.x);
                NuVecRotateY(&local_x, &local_x, candidate->camera_rotation.y);
                NuVecRotateX(&local_y, &local_y, candidate->camera_rotation.x);
                NuVecRotateY(&local_y, &local_y, candidate->camera_rotation.y);
                projection_x = NuVecDot(&scratch, &local_x);
                projection_y = NuVecDot(&scratch, &local_y);
                projection_x *= sock->camera_local_x_ratio;
                projection_y *= sock->camera_vertical_ratio;
                NuVecScale(&local_x, &local_x, projection_x);
                NuVecScale(&local_y, &local_y, projection_y);
                NuVecAdd(&candidate_camera, &local_x, &local_y);
                NuVecAdd(&candidate_camera, &candidate_camera, &candidate->camera_position);
            } else {
                candidate_camera = candidate->camera_position;
            }

            if (sock->camera_rail_offset != 0.0f) {
                scratch.x = scratch.y = 0.0f;
                scratch.z = 1.0f;
                NuVecRotateX(&scratch, &scratch, candidate->camera_rotation.x);
                NuVecRotateY(&scratch, &scratch, candidate->camera_rotation.y);
                working_scale = sock->camera_rail_offset;
                candidate_camera.x = scratch.x * working_scale + candidate_camera.x;
                candidate_camera.y = scratch.y * working_scale + candidate_camera.y;
                candidate_camera.z = scratch.z * working_scale + candidate_camera.z;
            }

            if (sock->lateral != NULL) {
                SockSysPointAlongSpline(&scratch, sock->lateral, candidate->segment, candidate->next_segment, candidate->ratio);
                local_right.x = 1.0f;
                local_right.z = 0.0f;
                local_right.y = 0.0f;
                NuVecRotateY(&local_right, &local_right, candidate->midpoint_rotation.y);
                displacement.x = scratch.x - candidate->midpoint.x;
                displacement.z = scratch.z - candidate->midpoint.z;
                magnitude = (local_right.x * displacement.x) + (local_right.z * displacement.z);

                SockSysPointAlongSpline(&scratch, sock->a, candidate->segment, candidate->next_segment, candidate->ratio);
                displacement.x = scratch.x - candidate->midpoint.x;
                displacement.z = scratch.z - candidate->midpoint.z;
                half_width = NuFsqrt(displacement.x * displacement.x + displacement.z * displacement.z);
                SockSysPointAlongSpline(&scratch, sock->b, candidate->segment, candidate->next_segment, candidate->ratio);
                displacement.x = scratch.x - candidate->midpoint.x;
                displacement.z = scratch.z - candidate->midpoint.z;
                half_width += NuFsqrt(displacement.x * displacement.x + displacement.z * displacement.z);
                half_width = half_width * 0.5f;
                if (half_width > 0.0f) {
                    lateral_ratio = magnitude / half_width * working_scale;
                } else {
                    lateral_ratio = 0.0f;
                }
            } else {
                lateral_ratio = sock->camera_lateral_ratio;
            }

            if (lateral_ratio != 0.0f && (sock->flags & SOCK_FLAG_PROJECT_CAMERA_FROM_PLAYER) == 0) {
                displacement.x = (average_camera_position.x - candidate->midpoint.x) * lateral_ratio;
                displacement.z = (average_camera_position.z - candidate->midpoint.z) * lateral_ratio;
                if (sock->left != NULL || sock->right != NULL) {
                    magnitude = NuFsqrt(displacement.x * displacement.x + displacement.z * displacement.z);
                    local_right.x = 1.0f;
                    local_right.z = 0.0f;
                    local_right.y = 0.0f;
                    NuVecRotateY(&local_right, &local_right, candidate->midpoint_rotation.y);
                    side = local_right.x * displacement.x + local_right.z * displacement.z;
                    have_limit = 0;
                    if (side < 0.0f) {
                        if (sock->left != NULL) {
                            SockSysPointAlongSpline(&scratch, sock->left, candidate->segment, candidate->next_segment, candidate->ratio);
                            have_limit = 1;
                        }
                    } else if (sock->right != NULL) {
                        SockSysPointAlongSpline(&scratch, sock->right, candidate->segment, candidate->next_segment, candidate->ratio);
                        have_limit = 1;
                    }
                    if (have_limit) {
                        NUVEC limit_offset;

                        limit_offset.x = scratch.x - candidate->camera_position.x;
                        limit_offset.z = scratch.z - candidate->camera_position.z;
                        half_width = NuFsqrt(limit_offset.x * limit_offset.x + limit_offset.z * limit_offset.z);
                        if (magnitude > half_width) {
                            working_scale = half_width / magnitude;
                            displacement.x = displacement.x * working_scale;
                            displacement.z = displacement.z * working_scale;
                        }
                    }
                }
                candidate_camera.x += displacement.x;
                candidate_camera.z += displacement.z;
            }

            if (sock->camera_vertical_ratio != 0.0f && (sock->flags & SOCK_FLAG_PROJECT_CAMERA_FROM_PLAYER) == 0) {
                displacement.y = sock->camera_vertical_ratio * (average_camera_position.y - candidate->midpoint.y);
                candidate_camera.y += displacement.y;
            }

            if ((sock->camera_arena_blend.x > 0.0f || sock->camera_arena_blend.y > 0.0f || sock->camera_arena_blend.z > 0.0f) &&
                (sock->camera_arena_offset.x != 0.0f || sock->camera_arena_offset.y != 0.0f || sock->camera_arena_offset.z != 0.0f)) {
                NuVecAdd(&scratch, &average_player_position, &sock->camera_arena_offset);
                if (sock->camera_arena_blend.x < 1.0f) {
                    candidate_camera.x = (scratch.x - candidate_camera.x) * sock->camera_arena_blend.x + candidate_camera.x;
                } else {
                    candidate_camera.x = scratch.x;
                }
                if (sock->camera_arena_blend.y < 1.0f) {
                    candidate_camera.y = (scratch.y - candidate_camera.y) * sock->camera_arena_blend.y + candidate_camera.y;
                } else {
                    candidate_camera.y = scratch.y;
                }
                if (sock->camera_arena_blend.z < 1.0f) {
                    candidate_camera.z = (scratch.z - candidate_camera.z) * sock->camera_arena_blend.z + candidate_camera.z;
                } else {
                    candidate_camera.z = scratch.z;
                }
                if ((sock->flags & SOCK_FLAG_CLAMP_TARGET_Y) != 0) {
                    candidate_camera.y = EnforceSockYLimits(candidate_camera.y, candidate, sock_sys);
                }
            } else if (sock->camera_arena_offset.y != 0.0f) {
                height_sum = 0.0f;
                for (player = 0; player < player_count; ++player) {
                    height_sum += player_camera_positions[player].y;
                    height_sum += sock->camera_arena_offset.y;
                }
                candidate_camera.y = height_sum / rounded_player_count;
                if ((sock->flags & SOCK_FLAG_CLAMP_TARGET_Y) != 0) {
                    candidate_camera.y = EnforceSockYLimits(candidate_camera.y, candidate, sock_sys);
                }
            }

            if (sock->camera_distance_to_target != 0.0f) {
                if ((sock->flags & SOCK_FLAG_CAMERA_DISTANCE_XZ) != 0) {
                    scratch.x = camera_target->x - candidate_camera.x;
                    scratch.y = 0.0f;
                    scratch.z = camera_target->z - candidate_camera.z;
                } else {
                    NuVecSub(&scratch, camera_target, &candidate_camera);
                }
                NuVecNorm(&scratch, &scratch);
                candidate_camera.x = camera_target->x - scratch.x * sock->camera_distance_to_target;
                candidate_camera.z = camera_target->z - scratch.z * sock->camera_distance_to_target;
                if ((sock->flags & SOCK_FLAG_CAMERA_DISTANCE_XZ) == 0) {
                    candidate_camera.y = camera_target->y - scratch.y * sock->camera_distance_to_target;
                }
            } else {
                if (sock->camera_pullback_ratio != 0.0f) {
                    candidate_camera.x = (camera_target->x - candidate_camera.x) * sock->camera_pullback_ratio + candidate_camera.x;
                    candidate_camera.y = (camera_target->y - candidate_camera.y) * sock->camera_pullback_ratio + candidate_camera.y;
                    candidate_camera.z = (camera_target->z - candidate_camera.z) * sock->camera_pullback_ratio + candidate_camera.z;
                }
            }

            if (sock->look_ratio_xz != 1.0f || sock->look_ratio_y != 1.0f || sock->look_ahead_segments != 0) {
                if (sock->look != NULL) {
                    SockSysPointAlongSpline(&look_position, sock->look, candidate->segment, candidate->next_segment, candidate->ratio);
                } else {
                    int difference;
                    int difference2;
                    int look_from;
                    int look_to;

                    look_position.x = look_position.y = 0.0f;
                    look_position.z = NuVecDist(&candidate_camera, camera_target, NULL);
                    if (SockSegmentsAhead(sock, candidate->segment, &look_from, &look_to) != 0) {
                        difference = sock->cam_rotations[look_to].x - sock->cam_rotations[look_from].x;
                        if (difference > 0x8000) {
                            difference -= 0x10000;
                        } else if (difference < -0x8000) {
                            difference += 0x10000;
                        }
                        pitch = (u16)(int)(sock->cam_rotations[look_from].x + difference * candidate->ratio);
                        {
                            difference2 = sock->cam_rotations[look_to].y - sock->cam_rotations[look_from].y;
                            if (difference2 > 0x8000) {
                                difference2 -= 0x10000;
                            } else if (difference2 < -0x8000) {
                                difference2 += 0x10000;
                            }
                            yaw = (u16)(int)(sock->cam_rotations[look_from].y + difference2 * candidate->ratio);
                        }
                        NuVecRotateX(&look_position, &look_position, pitch);
                        NuVecRotateY(&look_position, &look_position, yaw - 0x1555);
                    } else {
                        NuVecRotateX(&look_position, &look_position, candidate->camera_rotation.x);
                        NuVecRotateY(&look_position, &look_position, candidate->camera_rotation.y);
                    }
                    NuVecAdd(&look_position, &look_position, &candidate_camera);
                }
                accumulated_target.x = (camera_target->x - look_position.x) * sock->look_ratio_xz + look_position.x + accumulated_target.x;
                accumulated_target.y = (camera_target->y - look_position.y) * sock->look_ratio_y + look_position.y + accumulated_target.y;
                accumulated_target.z = (camera_target->z - look_position.z) * sock->look_ratio_xz + look_position.z + accumulated_target.z;
            } else {
                NuVecAdd(&accumulated_target, &accumulated_target, camera_target);
            }

            NuVecAdd(camera_position, camera_position, &candidate_camera);
            if (overlap_blend != NULL) {
                *overlap_blend += sock->overlap_blend_ratio;
            }
            if (position_seek != NULL) {
                *position_seek += sock->cam_pos_seek;
            }
            if (angle_seek != NULL) {
                *angle_seek += sock->cam_angle_seek;
            }
            if (camera_shake != NULL) {
                *camera_shake += sock->camera_shake;
            }
            single_player_pullback += sock->single_player_pullback;
            two_player_pullback += sock->two_player_pullback;
            camera_height_above_ground += sock->camera_height_above_ground;
            ++contributing_sockets;
        }
    }

    if (contributing_sockets > 0) {
        working_scale = 1.0f / contributing_sockets;
        NuVecScale(camera_position, camera_position, working_scale);
        if (overlap_blend != NULL) {
            *overlap_blend *= working_scale;
        }
        if (position_seek != NULL) {
            *position_seek *= working_scale;
        }
        if (angle_seek != NULL) {
            *angle_seek *= working_scale;
        }
        if (camera_shake != NULL) {
            *camera_shake *= working_scale;
        }
        single_player_pullback *= working_scale;
        two_player_pullback *= working_scale;
        if (separation_scale != NULL) {
            *separation_scale = two_player_pullback * working_scale;
        }
        NuVecScale(camera_target, &accumulated_target, working_scale);
        camera_height_above_ground *= working_scale;
    }

    if (camera_height_above_ground > 0.0f) {
        height_sum = NewShadow(camera_position, 0.0f, 5.0f, -1);
        if (height_sum != 2000000.0f && camera_position->y < height_sum + camera_height_above_ground) {
            camera_position->y = height_sum + camera_height_above_ground;
        }
    }

    if (player_count == 1 && single_player_pullback != 0.0f) {
        working_scale = NuVecDist(camera_target, camera_position, &scratch);
        if (working_scale > 1.0f) {
            NuVecNorm(&scratch, &scratch);
            if (working_scale - single_player_pullback < 1.0f) {
                single_player_pullback = working_scale - 1.0f;
            }
            camera_position->x = scratch.x * single_player_pullback + camera_position->x;
            camera_position->y = scratch.y * single_player_pullback + camera_position->y;
            camera_position->z = scratch.z * single_player_pullback + camera_position->z;
        }
    }
    if (player_count == 2 && two_player_pullback != 0.0f) {
        if (camera_socket_position->sock_index != -1 &&
            (sock_sys->socks[camera_socket_position->sock_index].flags & SOCK_FLAG_TWO_PLAYER_PLANAR_PULLBACK) != 0) {
            pair_offset = NuVecXZDist(&player_camera_positions[0], &player_camera_positions[1], NULL);
            pair_offset *= -two_player_pullback;
            working_scale = NuVecXZDist(camera_target, camera_position, &scratch);
            NuVecNorm(&scratch, &scratch);
            if (working_scale - pair_offset < 1.0f) {
                pair_offset = working_scale - 1.0f;
            }
            camera_position->x = scratch.x * pair_offset + camera_position->x;
            camera_position->z = scratch.z * pair_offset + camera_position->z;
        } else {
            pair_offset = NuVecDist(&player_camera_positions[0], &player_camera_positions[1], NULL);
            pair_offset *= -two_player_pullback;
            working_scale = NuVecDist(camera_target, camera_position, &scratch);
            NuVecNorm(&scratch, &scratch);
            if (working_scale - pair_offset < 1.0f) {
                pair_offset = working_scale - 1.0f;
            }
            camera_position->x = scratch.x * pair_offset + camera_position->x;
            camera_position->y = scratch.y * pair_offset + camera_position->y;
            camera_position->z = scratch.z * pair_offset + camera_position->z;
        }
    }
    return 1;
}
