// from saga-pc src/legoapi/utilities.cpp
#include "nu2api/numath/nutrig.h"
#include "gameapi/gamelib/audio.h"

#include <string.h>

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

typedef struct SPLINEPOS_s {
    struct nugspline_s *spline;
    short segment;
    char looping;

    union {
        unsigned char reached_end;
        unsigned char finished;
    };

    union {
        float segment_distance;
        float distance;
    };

    float segment_length;
    NUVEC position;

    union {
        float along;
        float normalized_position;
    };
} SPLINEPOS;

void MoveSplinePosition(SPLINEPOS *position, float distance);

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
