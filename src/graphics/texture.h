#ifndef TEXTURE_H
#define TEXTURE_H

#include "glad/glad.h"
#include "../math/vec2.h"

enum texture_filter {
    TEXTURE_FILTER_LINEAR = 0,
    TEXTURE_FILTER_NEAREST,
};

enum texture_mipmap_level_filter {
    TEXTURE_MIPMAP_LEVEL_FILTER_LINEAR = 0,
    TEXTURE_MIPMAP_LEVEL_FILTER_NEAREST,
};

enum texture_wrap {
    TEXTURE_WRAP_BORDER = 0,
    TEXTURE_WRAP_REPEAT,
};

struct texture {
    GLuint gl_id;
    enum texture_filter filter;
    enum texture_wrap wrap;
    int width;
    int height;
    bool mipmap_enabled;
    enum texture_mipmap_level_filter mipmap_level_filter;
    bool mipmap_max_level_enabled;
    int mipmap_max_level;
};

void texture_init(struct texture *texture, enum texture_filter filter,
                  enum texture_wrap wrap);
void texture_destroy(struct texture *texture);
void texture_mipmap(struct texture *texture);
void texture_bind(struct texture *texture);
void texture_load(struct texture *texture, char *path);

#endif
