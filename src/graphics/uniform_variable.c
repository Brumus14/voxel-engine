#include "uniform_variable.h"

#include <stdbool.h>
#include "../util/gl.h"

void uniform_variable_init(struct uniform_variable *uniform,
                           struct shader_program *program, const char *name,
                           enum uniform_variable_type type) {
    uniform->type = type;
    uniform->location =
        GL_CALL_R(glGetUniformLocation(program->gl_id, name), GLint);
}

void uniform_variable_set(struct uniform_variable *uniform, void *value) {
    switch (uniform->type) {
    case UNIFORM_VARIABLE_TYPE_FLOAT_1:
        GL_CALL(glUniform1fv(uniform->location, 1, value));
        break;
    case UNIFORM_VARIABLE_TYPE_FLOAT_2:
        GL_CALL(glUniform2fv(uniform->location, 1, value));
        break;
    case UNIFORM_VARIABLE_TYPE_FLOAT_3:
        GL_CALL(glUniform3fv(uniform->location, 1, value));
        break;
    case UNIFORM_VARIABLE_TYPE_FLOAT_4:
        GL_CALL(glUniform4fv(uniform->location, 1, value));
        break;
    case UNIFORM_VARIABLE_TYPE_INT_1:
        GL_CALL(glUniform1iv(uniform->location, 1, value));
        break;
    case UNIFORM_VARIABLE_TYPE_INT_2:
        GL_CALL(glUniform2iv(uniform->location, 1, value));
        break;
    case UNIFORM_VARIABLE_TYPE_INT_3:
        GL_CALL(glUniform3iv(uniform->location, 1, value));
        break;
    case UNIFORM_VARIABLE_TYPE_INT_4:
        GL_CALL(glUniform4iv(uniform->location, 1, value));
        break;
    case UNIFORM_VARIABLE_TYPE_UINT_1:
        GL_CALL(glUniform1uiv(uniform->location, 1, value));
        break;
    case UNIFORM_VARIABLE_TYPE_UINT_2:
        GL_CALL(glUniform2uiv(uniform->location, 1, value));
        break;
    case UNIFORM_VARIABLE_TYPE_UINT_3:
        GL_CALL(glUniform3uiv(uniform->location, 1, value));
        break;
    case UNIFORM_VARIABLE_TYPE_UINT_4:
        GL_CALL(glUniform4uiv(uniform->location, 1, value));
        break;
    case UNIFORM_VARIABLE_TYPE_MATRIX_2X2:
        GL_CALL(glUniformMatrix2fv(uniform->location, 1, false, value));
        break;
    case UNIFORM_VARIABLE_TYPE_MATRIX_2X3:
        GL_CALL(glUniformMatrix2x3fv(uniform->location, 1, false, value));
        break;
    case UNIFORM_VARIABLE_TYPE_MATRIX_3X2:
        GL_CALL(glUniformMatrix3x2fv(uniform->location, 1, false, value));
        break;
    case UNIFORM_VARIABLE_TYPE_MATRIX_3X3:
        GL_CALL(glUniformMatrix3fv(uniform->location, 1, false, value));
        break;
    case UNIFORM_VARIABLE_TYPE_MATRIX_2X4:
        GL_CALL(glUniformMatrix2x4fv(uniform->location, 1, false, value));
        break;
    case UNIFORM_VARIABLE_TYPE_MATRIX_4X2:
        GL_CALL(glUniformMatrix4x2fv(uniform->location, 1, false, value));
        break;
    case UNIFORM_VARIABLE_TYPE_MATRIX_3X4:
        GL_CALL(glUniformMatrix3x4fv(uniform->location, 1, false, value));
        break;
    case UNIFORM_VARIABLE_TYPE_MATRIX_4X3:
        GL_CALL(glUniformMatrix4x3fv(uniform->location, 1, false, value));
        break;
    case UNIFORM_VARIABLE_TYPE_MATRIX_4X4:
        GL_CALL(glUniformMatrix4fv(uniform->location, 1, false, value));
        break;
    }
}
