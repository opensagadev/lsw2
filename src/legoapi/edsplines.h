// from saga-pc src/legoapi/render/fx/edsplines.h
#ifndef EDSPLINES_H
#define EDSPLINES_H

#ifdef __cplusplus
extern "C" {
#endif
#include "nu2api/numath/nuvec.h"
#ifdef __cplusplus
}
#endif

/* A position that moves along a spline. */
typedef struct SPLINEPOS {
    struct nugspline_s *spline; /* 0x00 */
    i16 segment;                /* 0x04 */
    signed char looping;        /* 0x06 */

    union { /* 0x07 */
        unsigned char reached_end;
        unsigned char finished;
    };

    union { /* 0x08 */
        float segment_distance;
        float distance;
    };

    float segment_length; /* 0x0c */
    NUVEC position;       /* 0x10 */

    union { /* 0x1c */
        float along;
        float normalized_position;
    };
} SPLINEPOS;

#ifdef __cplusplus
extern "C" {
#endif
    void PointAlongSpline(struct nugspline_s *spline, float along, NUVEC *result, u16 *yaw, u16 *pitch, int looping);
    void MoveSplinePosition(SPLINEPOS *position, float distance);
    void GetNearestSplinePos(NUVEC *origin, SPLINEPOS *result, struct nugspline_s *spline, int looping);
    void InitSplinePosition(SPLINEPOS *position, struct nugspline_s *spline, float distance, int looping);
#ifdef __cplusplus
}
#endif

#endif
