// from saga-pc src/legoapi/utilities.cpp
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
#include "gameapi/gamelib/audio.h"
#include "legoapi/edsplines.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/gamecam.h"
#include "legogame/levels.h"
#include "nu2api/numath/numtx.h"

#include <string.h>

/* The level with floors of different heights: only two of its socks reflect at the height of the level. */
#define LEVEL_REFLECTION_BY_SOCK 0x28

void PlatOnOff(int platform_index, int enabled);
float NewShadowEx(NUVEC *position, float unused, float height_above, float roof_range, int mask);

NUVEC v100 = {1.0f};
NUVEC v010 = {0.0f, 1.0f};
NUVEC v001 = {0.0f, 0.0f, 1.0f};
NUVEC v111 = {1.0f, 1.0f, 1.0f};

int InsideLineXZ(float x, float z, float x0, float z0, float x1, float z1) {
    return (x - x0) * (z1 - z0) + (x0 - x1) * (z - z0) >= 0.0f;
}

int LineIntersectXY(NUVEC *a, NUVEC *b, NUVEC *c, NUVEC *d, NUVEC *first, NUVEC *second) {
    float t_numerator = (d->x - c->x) * (a->y - c->y) - (d->y - c->y) * (a->x - c->x);
    float t_denominator = (d->y - c->y) * (b->x - a->x) - (d->x - c->x) * (b->y - a->y);
    float u_numerator = (b->x - a->x) * (a->y - c->y) - (b->y - a->y) * (a->x - c->x);
    float u_denominator = (d->y - c->y) * (b->x - a->x) - (d->x - c->x) * (b->y - a->y);
    float t;
    float u;

    if (t_numerator == 0.0f && t_denominator == 0.0f && u_numerator == 0.0f && u_denominator == 0.0f) {
        return 0;
    }
    if (t_denominator == 0.0f || u_denominator == 0.0f) {
        return 0;
    }
    t = t_numerator / t_denominator;
    u = u_numerator / u_denominator;
    if (first != NULL) {
        first->x = (b->x - a->x) * t + a->x;
        first->y = (b->y - a->y) * t + a->y;
    }
    if (second != NULL) {
        second->x = (d->x - c->x) * u + c->x;
        second->y = (d->y - c->y) * u + c->y;
    }
    return t >= 0.0f && t <= 1.0f && u >= 0.0f && u <= 1.0f;
}

extern unsigned short temp_zrot;
extern unsigned short temp_xrot;

int XZLinesIntersect(NUVEC *a, NUVEC *b, NUVEC *c, NUVEC *d, float *first, float *second) {
    int angle;
    NUVEC ac;
    NUVEC bc;
    NUVEC ca;
    NUVEC da;
    NUVEC direction;
    NuVecSub(&direction, b, a);
    angle = NuAtan2D(direction.x, direction.z);
    NuVecSub(&ca, c, a);
    NuVecRotateY(&ca, &ca, -angle);
    NuVecSub(&da, d, a);
    NuVecRotateY(&da, &da, -angle);
    if (NuFsign(ca.x) != NuFsign(da.x)) {
        NuVecSub(&direction, d, c);
        angle = NuAtan2D(direction.x, direction.z);
        NuVecSub(&ac, a, c);
        NuVecRotateY(&ac, &ac, -angle);
        NuVecSub(&bc, b, c);
        NuVecRotateY(&bc, &bc, -angle);
        if (NuFsign(ac.x) != NuFsign(bc.x)) {
            *first = NuFabs(ac.x) / (NuFabs(ac.x) + NuFabs(bc.x));
            *second = NuFabs(ca.x) / (NuFabs(ca.x) + NuFabs(da.x));
            return 1;
        }
    }
    return 0;
}

void FindAnglesZX(NUVEC *normal, unsigned short *x_rotation, unsigned short *z_rotation) {
    unsigned short x_angle = (unsigned short)NuAtan2D(normal->z, normal->y);
    NUVEC rotated;
    unsigned short z_angle;

    if (x_rotation != NULL) {
        *x_rotation = x_angle;
    }
    temp_zrot = x_angle;
    NuVecRotateX(&rotated, normal, 0 - x_angle);
    z_angle = (unsigned short)NuAtan2D(rotated.x, rotated.y);
    if (z_rotation != NULL) {
        *z_rotation = (unsigned short)-z_angle;
    }
    temp_xrot = (unsigned short)-z_angle;
}

extern unsigned short temp_yrot;
int i_temp_xrot = 0;

void FindAnglesXY(NUVEC *direction, u16 *x_rotation, u16 *y_rotation) {
    temp_yrot = (u16)NuAtan2D(direction->x, direction->z);
    if (y_rotation) {
        *y_rotation = temp_yrot;
    }
    i_temp_xrot = -NuAtan2D(direction->y, NuFsqrt(direction->x * direction->x + direction->z * direction->z));
    temp_zrot = (u16)i_temp_xrot;
    if (x_rotation) {
        *x_rotation = temp_zrot;
    }
}

void GetRotationAngles(NUVEC *direction, unsigned short *x_rotation, unsigned short *y_rotation) {
    NUVEC rotated;
    NUVEC copy = *direction;
    unsigned short y_angle = (unsigned short)-NuAtan2D(copy.z, copy.x);
    NuVecRotateY(&rotated, &copy, -y_angle);
    *x_rotation = (unsigned short)-NuAtan2D(rotated.x, rotated.y);
    *y_rotation = y_angle;
}

int SphereSphereOverlap(NUVEC *a, float radius_a, NUVEC *b, float radius_b) {
    float x = b->x - a->x;
    float y = b->y - a->y;
    float z = b->z - a->z;
    float radius = radius_a + radius_b;
    return x * x + y * y + z * z <= radius * radius;
}

int SphereSphereOverlapScaleY(NUVEC *position_a, float radius_a, float y_radius_a, NUVEC *position_b, float radius_b, float y_radius_b) {
    float dx = position_b->x - position_a->x;
    float dz = position_b->z - position_a->z;
    float dy = position_b->y - position_a->y;
    float radius;
    if (radius_a != y_radius_a || radius_b != y_radius_b) {
        dy *= (radius_a + radius_b) / (y_radius_a + y_radius_b);
    }
    radius = radius_a + radius_b;
    return dx * dx + dy * dy + dz * dz <= radius * radius;
}

int RotDiff(unsigned short current, unsigned short target) {
    int difference = target - current;

    if (difference > 0x8000) {
        difference -= 0x10000;
    } else if (difference < -0x8000) {
        difference += 0x10000;
    }
    return difference;
}

extern float FRAMETIME;

unsigned short SeekRot(unsigned short current, unsigned short target, float rate) {
    float blend;
    int difference;
    int angle;

    blend = rate * FRAMETIME;
    if (blend > 1.0f) {
        blend = 1.0f;
    }
    difference = target - current;
    if (difference > 0x8000) {
        difference -= 0x10000;
    } else if (difference < -0x8000) {
        difference += 0x10000;
    }
    angle = (int)((float)current + (float)difference * blend);
    return (unsigned short)angle;
}

float SeekLinearF(float current, float target, float step) {
    if (current > target) {
        current -= step;
        if (current < target) {
            current = target;
        }
    } else if (current < target) {
        current += step;
        if (current > target) {
            current = target;
        }
    }
    return current;
}

u16 TurnRot(u16 current, u16 target, int speed) {
    int step;
    int difference;

    if (target == current) {
        return target;
    }
    step = (int)(speed * FRAMETIME);
    difference = target - current;
    if (difference > 0x8000) {
        difference -= 0x10000;
    } else if (difference < -0x8000) {
        difference += 0x10000;
    }
    if (difference > 0) {
        if (difference <= step) {
            return target;
        }
        return (u16)(current + step);
    } else {
        if (difference >= -step) {
            return target;
        }
        return (u16)(current - step);
    }
}

static void SplinePointAngles(NUGSPLINE *spline, int index, int looping, u16 *pitch, u16 *angle) {
    NUVEC *current;
    NUVEC *previous;
    NUVEC *next;
    int previous_index;
    int next_index;
    float dx;
    float dy;
    float dz;

    if (pitch == NULL && angle == NULL) {
        return;
    }
    dx = dy = dz = 0.0f;
    current = &((NUVEC *)spline->pts)[index];
    previous = NULL;
    previous_index = index - 1;
    if (previous_index < 0 && looping) {
        previous = &((NUVEC *)spline->pts)[spline->len - 1];
    } else if (previous_index >= 0) {
        previous = &((NUVEC *)spline->pts)[previous_index];
    }
    if (previous != NULL) {
        dx += current->x - previous->x;
        dy += current->y - previous->y;
        dz += current->z - previous->z;
    }
    next = NULL;
    next_index = index + 1;
    if (next_index >= spline->len && looping) {
        next = (NUVEC *)spline->pts;
    } else if (next_index < spline->len) {
        next = &((NUVEC *)spline->pts)[next_index];
    }
    if (next != NULL) {
        dx += next->x - current->x;
        dy += next->y - current->y;
        dz += next->z - current->z;
    }
    if (pitch != NULL) {
        *pitch = NuAtan2D(dy, NuFsqrt(dx * dx + dz * dz));
    }
    if (angle != NULL) {
        *angle = NuAtan2D(dx, dz);
    }
}

void PointAlongSpline(NUGSPLINE *spline, float along, NUVEC *position, u16 *angle, u16 *pitch, int looping) {
    unsigned int extent;
    unsigned int fixed;
    int index;
    int next_index;
    NUVEC *current;
    NUVEC *next;
    float fraction;
    u16 next_angle;
    u16 next_pitch;

    if (angle != NULL) {
        *angle = 0;
    }
    if (pitch != NULL) {
        *pitch = 0;
    }
    if (spline == NULL) {
        return;
    }
    if (along > 1.0f) {
        along = 1.0f;
    } else if (along < 0.0f) {
        along = 0.0f;
    }

    if (looping) {
        extent = (unsigned int)spline->len << 16;
    } else {
        extent = (unsigned int)(spline->len - 1) << 16;
    }
    fixed = (unsigned int)(int)((float)extent * along);
    index = (int)(fixed >> 16);
    current = &((NUVEC *)spline->pts)[index];
    *position = *current;
    SplinePointAngles(spline, index, looping, pitch, angle);
    next_index = index + 1;
    if (next_index >= spline->len) {
        if (!looping) {
            return;
        }
        next_index = 0;
    } else if (next_index < 0) {
        return;
    }
    fixed &= 0xffff;
    if (fixed == 0) {
        return;
    }

    next = &((NUVEC *)spline->pts)[next_index];
    fraction = fixed * (1.0f / 65536.0f);
    position->x += (next->x - current->x) * fraction;
    position->y += (next->y - current->y) * fraction;
    position->z += (next->z - current->z) * fraction;
    SplinePointAngles(spline, next_index, looping, pitch != NULL ? &next_pitch : NULL, angle != NULL ? &next_angle : NULL);
    if (angle != NULL) {
        *angle += (int)(RotDiff(*angle, next_angle) * fraction);
    }
    if (pitch != NULL) {
        *pitch += (int)(RotDiff(*pitch, next_pitch) * fraction);
    }
}

void MoveSplinePosition(SPLINEPOS *position, float distance) {
    int points;
    NUVEC offset;
    NUVEC *current;
    NUVEC *next;
    float fraction;

    if (position == NULL || position->spline == NULL || position->spline->len <= 1) {
        return;
    }
    if (position->looping) {
        points = position->spline->len + 1;
    } else {
        points = position->spline->len;
    }
    if (position->segment >= points - 1) {
        return;
    }

    if (distance >= 0.0f) {
        if (distance > 0.0f) {
            do {
                position->segment_distance += distance;
                if (!(position->segment_distance >= position->segment_length)) {
                    current = (NUVEC *)((u8 *)(position->spline)->pts + position->segment * (position->spline)->ptsize);
                    next = (NUVEC *)((u8 *)(position->spline)->pts +
                                     ((position->segment + 1) % position->spline->len) * (position->spline)->ptsize);
                    NuVecSub(&offset, next, current);
                    NuVecScale(&offset, &offset,
                               position->segment_length != 0.0f ? position->segment_distance / position->segment_length : 0.0f);
                    NuVecAdd(&position->position, current, &offset);
                    break;
                }
                distance = position->segment_distance - position->segment_length;
                position->segment++;
                if (position->segment >= points - 1) {
                    if (!position->looping) {
                        position->finished = 1;
                        position->position = *((NUVEC *)((u8 *)(position->spline)->pts + position->segment * (position->spline)->ptsize));
                        position->segment--;
                        position->along = 1.0f;
                        position->segment_distance = position->segment_length;
                        return;
                    }
                    position->segment = 0;
                }
                current = (NUVEC *)((u8 *)(position->spline)->pts + position->segment * (position->spline)->ptsize);
                next = (NUVEC *)((u8 *)(position->spline)->pts +
                                 ((position->segment + 1) % position->spline->len) * (position->spline)->ptsize);
                position->segment_distance = 0.0f;
                position->segment_length = NuVecDist(next, current, &offset);
                if (distance == 0.0f) {
                    position->position = *current;
                }
            } while (distance > 0.0f);
        }
    } else if (position->segment >= 0 && distance < 0.0f) {
        do {
            position->segment_distance += distance;
            if (!(position->segment_distance < 0.0f)) {
                current = (NUVEC *)((u8 *)(position->spline)->pts + position->segment * (position->spline)->ptsize);
                next = (NUVEC *)((u8 *)(position->spline)->pts +
                                 ((position->segment + 1) % position->spline->len) * (position->spline)->ptsize);
                NuVecSub(&offset, next, current);
                fraction = position->segment_length != 0.0f ? position->segment_distance / position->segment_length : 0.0f;
                NuVecScale(&offset, &offset, fraction);
                NuVecAdd(&position->position, current, &offset);
                break;
            }
            distance = position->segment_distance;
            position->segment--;
            if (position->segment < 0) {
                if (!position->looping) {
                    position->finished = 1;
                    position->position = *((NUVEC *)((u8 *)(position->spline)->pts + 0 * (position->spline)->ptsize));
                    position->along = 0.0f;
                    position->segment++;
                    position->segment_distance = 0.0f;
                    return;
                }
                position->segment = (i16)(points - 2);
            }
            current = (NUVEC *)((u8 *)(position->spline)->pts + position->segment * (position->spline)->ptsize);
            next =
                (NUVEC *)((u8 *)(position->spline)->pts + ((position->segment + 1) % position->spline->len) * (position->spline)->ptsize);
            position->segment_length = NuVecDist(next, current, &offset);
            position->segment_distance = position->segment_length;
            if (distance == 0.0f) {
                position->position = *next;
            }
        } while (distance < 0.0f);
    }
    position->along = (position->segment_distance / position->segment_length + position->segment) / (points - 1);
}

void GetNearestSplinePos(NUVEC *origin, SPLINEPOS *result, NUGSPLINE *spline, int looping) {
    float nearest = 1000000000.0f;
    int logical_count;
    int index;
    int stride;
    NUVEC *point;
    NUVEC *current;
    NUVEC *next;
    NUVEC offset;

    if (result == NULL) {
        return;
    }
    memset(result, 0, sizeof(*result));
    if (origin == NULL || spline == NULL || spline->len <= 1) {
        return;
    }
    result->spline = spline;
    result->looping = (char)looping;
    logical_count = result->looping ? spline->len + 1 : spline->len;
    point = (NUVEC *)spline->pts;
    index = 0;
    do {
        float distance = NuVecDistSqr(origin, point, &offset);
        if (distance < nearest) {
            nearest = distance;
            result->segment = (i16)index;
        }
        index++;
        point = (NUVEC *)((u8 *)point + result->spline->ptsize);
    } while (index < result->spline->len);

    spline = result->spline;
    stride = spline->ptsize;
    current = (NUVEC *)((u8 *)spline->pts + result->segment * stride);
    next = (NUVEC *)((u8 *)spline->pts + ((result->segment + 1) % spline->len) * stride);
    result->segment_distance = 0.0f;
    result->segment_length = NuVecDist(next, current, &offset);
    result->position = *current;
    nearest = result->segment_distance / result->segment_length;
    result->along = (nearest + result->segment) / (logical_count - 1);
}

int OnOrInsidePlane(NUVEC *point, NUVEC *plane_point, NUVEC *plane_normal, NUVEC *corrected_point, float normal_offset,
                    float *distance_out) {
    NUVEC test_point;
    float distance;
    float correction;
    if (normal_offset == 0.0f) {
        test_point = *point;
    } else {
        NuVecScale(&test_point, plane_normal, normal_offset);
        NuVecAdd(&test_point, &test_point, point);
    }
    distance = (float)(((double)test_point.x - (double)plane_point->x) * (double)plane_normal->x +
                       ((double)test_point.y - (double)plane_point->y) * (double)plane_normal->y +
                       ((double)test_point.z - (double)plane_point->z) * (double)plane_normal->z);
    if (distance_out != NULL) {
        *distance_out = distance;
    }
    if (distance <= 0.0f) {
        if (corrected_point != NULL) {
            correction = -(distance - 0.5f);
            NuVecScale(corrected_point, plane_normal, correction);
            NuVecAdd(corrected_point, corrected_point, point);
        }
        return 1;
    }
    return 0;
}

int LineIntersectSphere(NUVEC *origin, NUVEC *direction, NUVEC *center, float radius_squared, float *distance_squared) {
    NUVEC delta;
    float projection;
    float point_squared;
    float projection_squared;
    float distance;
    delta.x = center->x - origin->x;
    delta.y = center->y - origin->y;
    delta.z = center->z - origin->z;
    projection = direction->x * delta.x + direction->y * delta.y + direction->z * delta.z;
    if (projection < 0.0f) {
        return 0;
    }
    point_squared = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
    projection_squared = projection * projection;
    distance = point_squared - projection_squared;
    if (distance <= radius_squared) {
        if (distance_squared != NULL) {
            *distance_squared = distance;
        }
        return 1;
    }
    return 0;
}

int LineIntersectCircle(NUVEC *origin, NUVEC *direction, NUVEC *center, float radius_squared) {
    NUVEC delta;
    float projection;
    float point_squared;
    float projection_squared;
    float distance;
    delta.x = center->x - origin->x;
    delta.z = center->z - origin->z;
    projection = direction->x * delta.x + direction->z * delta.z;
    if (projection < 0.0f) {
        return 0;
    }
    point_squared = delta.x * delta.x + delta.z * delta.z;
    projection_squared = projection * projection;
    distance = point_squared - projection_squared;
    if (distance <= radius_squared) {
        return 1;
    }
    return 0;
}

void RotateGameMatrix(NUMTX *matrix, int order, unsigned short x, unsigned short y, unsigned short z) {
    switch (order) {
        case 0:
            if (x != 0) {
                NuMtxRotateX(matrix, x);
            }
            if (y != 0) {
                NuMtxRotateY(matrix, y);
            }
            if (z != 0) {
                NuMtxRotateZ(matrix, z);
            }
            break;
        case 1:
            if (y != 0) {
                NuMtxRotateY(matrix, y);
            }
            if (x != 0) {
                NuMtxRotateX(matrix, x);
            }
            if (z != 0) {
                NuMtxRotateZ(matrix, z);
            }
            break;
        case 2:
            if (y != 0) {
                NuMtxRotateY(matrix, y);
            }
            if (z != 0) {
                NuMtxRotateZ(matrix, z);
            }
            if (x != 0) {
                NuMtxRotateX(matrix, x);
            }
            break;
        case 3:
            if (z != 0) {
                NuMtxRotateZ(matrix, z);
            }
            if (x != 0) {
                NuMtxRotateX(matrix, x);
            }
            if (y != 0) {
                NuMtxRotateY(matrix, y);
            }
            break;
    }
}

int MatrixReflection(NUMTX *matrix, int axis, float plane, NUMTX *result) {
    switch (axis) {
        case 1:
            *result = *matrix;
            result->_00 = -result->_00;
            result->_10 = -result->_10;
            result->_20 = -result->_20;
            result->_30 = plane - (result->_30 - plane);
            return 1;
        case 2:
            if (WORLD->current_level->reflection_y != 2000000.0f &&
                (WORLD->level_idx != LEVEL_REFLECTION_BY_SOCK || GameCam->sock == 0 || GameCam->sock == 3)) {
                plane = WORLD->current_level->reflection_y;
            }
            *result = *matrix;
            result->_01 = -result->_01;
            result->_11 = -result->_11;
            result->_21 = -result->_21;
            result->_31 = plane - (result->_31 - plane);
            return 1;
        case 3:
            *result = *matrix;
            result->_02 = -result->_02;
            result->_12 = -result->_12;
            result->_22 = -result->_22;
            result->_32 = plane - (result->_32 - plane);
            return 1;
        default:
            return 0;
    }
}

int MatrixReflectionVU0_AXISY(NUMTX *matrix, float plane, NUMTX *result) {
    if (WORLD->current_level->reflection_y != 2000000.0f &&
        (WORLD->level_idx != LEVEL_REFLECTION_BY_SOCK || GameCam->sock == 0 || GameCam->sock == 3)) {
        plane = WORLD->current_level->reflection_y;
    }
    NuMtxCopy(result, matrix);
    result->_01 = -result->_01;
    result->_11 = -result->_11;
    result->_21 = -result->_21;
    result->_31 = plane - (result->_31 - plane);
    return 1;
}

void VecRotateAxis(NUVEC *vector, unsigned short angle, NUVEC *axis) {
    float cosine;
    float sine;
    NUVEC result;
    NuVecNorm(axis, axis);
    cosine = NuTrigTable[((angle + 0x4000) >> 1) & 0x7fff];
    sine = NuTrigTable[angle >> 1];
    result.x = 0.0f;
    result.x += ((1.0f - cosine) * axis->x * axis->x + cosine) * vector->x;
    result.x += ((1.0f - cosine) * axis->x * axis->y - axis->z * sine) * vector->y;
    result.x += ((1.0f - cosine) * axis->x * axis->z + axis->y * sine) * vector->z;
    result.y = 0.0f;
    result.y += ((1.0f - cosine) * axis->x * axis->y + axis->z * sine) * vector->x;
    result.y += ((1.0f - cosine) * axis->y * axis->y + cosine) * vector->y;
    result.y += ((1.0f - cosine) * axis->y * axis->z - axis->x * sine) * vector->z;
    result.z = 0.0f;
    result.z += ((1.0f - cosine) * axis->x * axis->z - axis->y * sine) * vector->x;
    result.z += ((1.0f - cosine) * axis->y * axis->z + axis->x * sine) * vector->y;
    result.z += ((1.0f - cosine) * axis->z * axis->z + cosine) * vector->z;
    vector->x = result.x;
    vector->y = result.y;
    vector->z = result.z;
}

void CalculateInterceptVector(NUVEC *origin, NUVEC *target, NUVEC *velocity, float speed, NUVEC *direction, NUVEC *intercept) {
    NUVEC prediction = *target;
    int i;
    for (i = 0; i < 3; ++i) {
        float distance;
        float time;
        NuVecSub(direction, &prediction, origin);
        distance = NuVecMag(direction);
        time = NuFdiv(distance, speed);
        NuVecAddScale(&prediction, target, velocity, time);
    }
    NuVecSub(direction, &prediction, origin);
    if (intercept != NULL) {
        *intercept = prediction;
    }
}

float GameShadow(GAMEOBJECT *object, NUVEC *position, float probe, int mask) {
    int platforms[16];
    int count = 0;
    int i;
    float height;

    if (object != NULL) {
        if (object->level_object_index != -1) {
            platforms[count++] = object->level_object_index;
        }
        if (LevVehicleCount > 0 && VehicleArea == 0 && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) == 0) {
            for (i = 0; i < LevVehicleCount; i++) {
                if (LevVehicle[i].object != NULL) {
                    platforms[count++] = LevVehicle[i].object->level_object_index;
                }
            }
        }
        for (i = 0; i < count; i++) {
            PlatOnOff(platforms[i], 0);
        }
    }
    height = NewShadowEx(position, 0.0f, probe, probe, mask);
    if (object != NULL && object->level_object_index != -1) {
        PlatOnOff(object->level_object_index, 1);
    }
    for (i = 0; i < count; i++) {
        PlatOnOff(platforms[i], 1);
    }
    return height;
}

int OutSideSplineArea(NUVEC *position, NUGSPLINE *spline, NUVEC *edge_end, NUVEC *edge_start, int inside) {
    float best = 1000000000.0f;
    int closest_index;
    int count;
    int i;
    NUVEC closest;

    if (position == NULL || spline == NULL) {
        return 0;
    }
    {
        NUVEC ray_start;
        NUVEC ray_end;
        NUVEC end;
        float start_y;
        float end_y;
        int intersections;
        int odd;
        ray_end = *position;
        ray_start = *position;
        start_y = ray_start.y;
        ray_start.y = -ray_start.z;
        ray_start.z = start_y;
        ray_end.z = ray_end.y;
        ray_end.y = 100000.0f;
        end = ((NUVEC *)spline->pts)[0];
        end_y = end.y;
        end.y = -end.z;
        end.z = end_y;
        intersections = 0;
        for (i = 1; i < spline->len; ++i) {
            NUVEC start = end;
            float next_y;
            end = ((NUVEC *)spline->pts)[i];
            next_y = end.y;
            end.y = -end.z;
            end.z = next_y;
            intersections += LineIntersectXY(&ray_start, &ray_end, &start, &end, NULL, NULL);
        }
        odd = intersections & 1;
        if (inside == 0) {
            if (odd != 0) {
                return 0;
            }
        } else if (odd == 0) {
            return 0;
        }
    }
    closest_index = 0;
    closest = ((NUVEC *)spline->pts)[0];
    count = spline->len;
    for (i = 0; i < count - 1; ++i) {
        NUVEC point = ((NUVEC *)spline->pts)[i];
        NUVEC delta;
        float distance;
        delta.x = point.x - position->x;
        delta.z = point.z - position->z;
        distance = delta.x * delta.x + delta.z * delta.z;
        if (distance < best) {
            closest = point;
            closest_index = i;
            best = distance;
        }
    }
    {
        NUVEC next_point;
        NUVEC previous_point;
        NUVEC start_point;
        int previous;
        int next;
        NUVEC to_next;
        NUVEC to_previous;
        float next_distance;
        float previous_distance;
        if (closest_index == 0) {
            next = closest_index + 1;
            previous = count - 2;
        } else if (closest_index == count - 2) {
            next = 0;
            previous = count - 3;
        } else {
            next = closest_index + 1;
            previous = closest_index - 1;
        }
        next_point = ((NUVEC *)spline->pts)[next];
        previous_point = ((NUVEC *)spline->pts)[previous];
        to_next.x = next_point.x - position->x;
        to_next.z = next_point.z - position->z;
        to_previous.x = previous_point.x - position->x;
        to_previous.z = previous_point.z - position->z;
        next_distance = to_next.x * to_next.x + to_next.z * to_next.z;
        previous_distance = to_previous.x * to_previous.x + to_previous.z * to_previous.z;
        if (next_distance < previous_distance) {
            start_point = closest;
            closest = next_point;
        } else {
            start_point = previous_point;
        }
        if (edge_end != NULL) {
            *edge_end = closest;
        }
        if (edge_start != NULL) {
            *edge_start = start_point;
        }
    }
    return 1;
}

void SeekVec(NUVEC *result, NUVEC *current, NUVEC *target, float rate) {
    float blend;

    blend = rate * FRAMETIME;
    if (blend > 1.0f) {
        blend = 1.0f;
    }
    result->x = current->x + (target->x - current->x) * blend;
    result->y = current->y + (target->y - current->y) * blend;
    result->z = current->z + (target->z - current->z) * blend;
}

float SeekValF(float current, float target, float rate) {
    float blend;

    blend = rate * FRAMETIME;
    if (blend > 1.0f) {
        blend = 1.0f;
    }
    return current + (target - current) * blend;
}

void InitSplinePosition(SPLINEPOS *position, NUGSPLINE *spline, float distance, int looping) {
    NUVEC offset;
    NUVEC *first;
    NUVEC *second;

    if (position == NULL) {
        return;
    }
    memset(position, 0, sizeof(*position));
    if (spline == NULL || spline->len <= 1) {
        return;
    }
    position->spline = spline;
    position->looping = (char)looping;
    first = (NUVEC *)((unsigned char *)(spline)->pts + 0 * (spline)->ptsize);
    second = (NUVEC *)((unsigned char *)(spline)->pts + 1 * (spline)->ptsize);
    position->segment_length = NuVecDist(second, first, &offset);
    if (distance > 0.0f) {
        MoveSplinePosition(position, distance);
    } else {
        position->position = *first;
        position->along = 0.0f;
    }
}
