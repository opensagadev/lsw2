// from saga-pc src/nu2api/socksysall.c
#include "nu2api/numath/nutrig.h"
#include "gameapi/gamelib/audio.h"

float SockDistanceToLineXZ(NUVEC *point, NUVEC *line_a, NUVEC *line_b) {
    unsigned short angle;

    union {
        float value;
        unsigned int bits;
    } result, absolute;

    angle = (unsigned short)-NuAtan2D(line_b->x - line_a->x, line_b->z - line_a->z);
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
