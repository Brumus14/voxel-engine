#ifndef TEXTURE_ARRAY_H
#define TEXTURE_ARRAY_H

#include "glad/glad.h"
#include "../math/vec2.h"

// TODO: Move this to some common texture header
enum texture_array_filter {
    TEXTURE_ARRAY_FILTER_LINEAR = 0,
    TEXTURE_ARRAY_FILTER_NEAREST,
};

enum texture_array_mipmap_level_filter {
    TEXTURE_ARRAY_MIPMAP_LEVEL_FILTER_LINEAR = 0,
    TEXTURE_ARRAY_MIPMAP_LEVEL_FILTER_NEAREST,
};

enum texture_array_wrap {
    TEXTURE_ARRAY_WRAP_BORDER = 0,
    TEXTURE_ARRAY_WRAP_REPEAT,
};

struct texture_array {
    GLuint gl_id;
    enum texture_array_filter filter;
    enum texture_array_wrap wrap;
    int width;
    int height;
    int layer_count;
    // TODO: This probably shouldn't be here?
    int tiles_width;
    int tiles_height;
    bool mipmap_enabled;
    float anisotropic_level;
    enum texture_array_mipmap_level_filter mipmap_level_filter;
};

void texture_array_init(struct texture_array *texture,
                        enum texture_array_filter filter,
                        enum texture_array_wrap wrap);
void texture_array_destroy(struct texture_array *texture);
void texture_array_bind(struct texture_array *texture);
void texture_array_load(struct texture_array *texture, char *path,
                        int tiles_width, int tiles_height);

#endif
