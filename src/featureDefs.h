#ifndef FEATURE_DEFS_H
#define FEATURE_DEFS_H

#include "stringImproved.h"
#include <cmath>

#define DISTANCE_UNIT_1K "km"

// A world unit is a metre.
inline string distanceText(float distance)
{
    const int meters = int(std::lround(distance));
    if (meters < 1000)
        return string(meters) + " m";
    return string(distance / 1000.0f, meters < 10000 ? 1 : 0) + " " DISTANCE_UNIT_1K;
}

#endif//FEATURE_DEFS_H
