#ifndef DIRECTION_H
#define DIRECTION_H

#include "../math/vec3.h"

enum direction {
    DIRECTION_NEG_X = 0,
    DIRECTION_POS_X,
    DIRECTION_NEG_Y,
    DIRECTION_POS_Y,
    DIRECTION_NEG_Z,
    DIRECTION_POS_Z,
};

// clang-format off
static const struct vec3i DIRECTIONS[6] = {
    {-1,  0,  0},
    { 1,  0,  0},
    { 0, -1,  0},
    { 0,  1,  0},
    { 0,  0, -1},
    { 0,  0,  1},
};
// clang-format on

#endif
