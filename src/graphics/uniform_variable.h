#ifndef UNIFORM_VARIABLE_H
#define UNIFORM_VARIABLE_H

#include "glad/glad.h"
#include "shader_program.h"

enum uniform_variable_type {
    UNIFORM_VARIABLE_TYPE_FLOAT_1,
    UNIFORM_VARIABLE_TYPE_FLOAT_2,
    UNIFORM_VARIABLE_TYPE_FLOAT_3,
    UNIFORM_VARIABLE_TYPE_FLOAT_4,
    UNIFORM_VARIABLE_TYPE_INT_1,
    UNIFORM_VARIABLE_TYPE_INT_2,
    UNIFORM_VARIABLE_TYPE_INT_3,
    UNIFORM_VARIABLE_TYPE_INT_4,
    UNIFORM_VARIABLE_TYPE_UINT_1,
    UNIFORM_VARIABLE_TYPE_UINT_2,
    UNIFORM_VARIABLE_TYPE_UINT_3,
    UNIFORM_VARIABLE_TYPE_UINT_4,
    UNIFORM_VARIABLE_TYPE_MATRIX_2X2,
    UNIFORM_VARIABLE_TYPE_MATRIX_2X3,
    UNIFORM_VARIABLE_TYPE_MATRIX_3X2,
    UNIFORM_VARIABLE_TYPE_MATRIX_3X3,
    UNIFORM_VARIABLE_TYPE_MATRIX_2X4,
    UNIFORM_VARIABLE_TYPE_MATRIX_4X2,
    UNIFORM_VARIABLE_TYPE_MATRIX_3X4,
    UNIFORM_VARIABLE_TYPE_MATRIX_4X3,
    UNIFORM_VARIABLE_TYPE_MATRIX_4X4,
};

struct uniform_variable {
    enum uniform_variable_type type;
    GLint location;
};

void uniform_variable_init(struct uniform_variable *uniform,
                           struct shader_program *program, const char *name,
                           enum uniform_variable_type type);
void uniform_variable_set(struct uniform_variable *uniform, void *value);

#endif
