#ifndef PARTICLETOOLS_H
#define PARTICLETOOLS_H

#include "CKAll.h"

// The original maps the 15-bit random value around integer midpoint 0x3fff.
#define HALF_RAND (CK_RANDOM_MAX / 2)
#define INVHALF_RAND (1.0f / HALF_RAND)
#define INV_RAND (1.0f / (float)CK_RANDOM_MAX)

inline float ParticleRandomSigned(CKContext *context)
{
    return (context->Random() - HALF_RAND) * INVHALF_RAND;
}

inline float ParticleRandomPositive(CKContext *context)
{
    return context->Random() * INV_RAND;
}

CKBOOL RayBoxIntersection(const VxBbox &box, VxVector &p0, VxVector &p1, VxVector &res, VxVector &norm);
CKBOOL RayInteriorBoxIntersection(const VxBbox &box, VxVector &p0, VxVector &p1, VxVector &res, VxVector &norm);
CKBOOL RaySphereIntersection(VxVector &p0, VxVector &p1, VxVector &res, VxVector &norm);
CKBOOL RayPlaneIntersection(VxVector &Normal, VxVector &pt, VxVector &ori, VxVector &dest, VxVector &res);
CKBOOL RayTubeIntersection(VxVector &p0, VxVector &p1, VxVector &res, VxVector &norm);

// //
// //
#endif
