#include "texture.h"

#include "stb_image.h"
#include "../util/gl.h"

GLenum to_gl_filter(enum texture_filter filter) {
    switch (filter) {
    case TEXTURE_FILTER_LINEAR:
        return GL_LINEAR;
    case TEXTURE_FILTER_NEAREST:
        return GL_NEAREST;
    default:
        fprintf(stderr, "texture filter not recognised\n");
        return GL_NEAREST;
    }
}

GLenum to_gl_wrap(enum texture_wrap wrap) {
    switch (wrap) {
    case TEXTURE_WRAP_BORDER:
        return GL_CLAMP_TO_BORDER;
    case TEXTURE_WRAP_REPEAT:
        return GL_REPEAT;
    default:
        fprintf(stderr, "texture wrap not recognised\n");
        return GL_CLAMP_TO_BORDER;
    }
}

GLenum to_gl_mipmap_filter(enum texture_filter filter,
                           enum texture_mipmap_level_filter level_filter) {
    switch (filter) {
    case TEXTURE_FILTER_NEAREST:
        switch (level_filter) {
        case TEXTURE_MIPMAP_LEVEL_FILTER_NEAREST:
            return GL_NEAREST_MIPMAP_NEAREST;
        case TEXTURE_MIPMAP_LEVEL_FILTER_LINEAR:
            return GL_NEAREST_MIPMAP_LINEAR;
        default:
            return GL_NEAREST_MIPMAP_LINEAR;
        }
    case TEXTURE_FILTER_LINEAR:
        switch (level_filter) {
        case TEXTURE_MIPMAP_LEVEL_FILTER_NEAREST:
            return GL_LINEAR_MIPMAP_NEAREST;
        case TEXTURE_MIPMAP_LEVEL_FILTER_LINEAR:
            return GL_LINEAR_MIPMAP_LINEAR;
        default:
            return GL_LINEAR_MIPMAP_LINEAR;
        }
    default:
        return GL_LINEAR_MIPMAP_LINEAR;
    }
}

void texture_init(struct texture *texture, enum texture_filter filter,
                  enum texture_wrap wrap) {
    GL_CALL(glGenTextures(1, &texture->gl_id));
    texture->filter = filter;
    texture->wrap = wrap;
    texture->mipmap_enabled = false;
}

void texture_destroy(struct texture *texture) {
    GL_CALL(glDeleteTextures(1, &texture->gl_id));
}

void texture_mipmap(struct texture *texture) {
    GL_CALL(glGenerateMipmap(GL_TEXTURE_2D));

    if (texture->mipmap_max_level_enabled) {
        GL_CALL(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL,
                                texture->mipmap_max_level));
    }
}

void texture_bind(struct texture *texture) {
    GL_CALL(glActiveTexture(GL_TEXTURE0));
    GL_CALL(glBindTexture(GL_TEXTURE_2D, texture->gl_id));

    GLenum gl_filter = to_gl_filter(texture->filter);
    GLenum gl_wrap = to_gl_wrap(texture->wrap);

    if (texture->mipmap_enabled) {
        GLenum gl_mipmap_filter =
            to_gl_mipmap_filter(texture->filter, texture->mipmap_level_filter);

        GL_CALL(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                                gl_mipmap_filter));
    } else {
        GL_CALL(
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, gl_filter));
    }

    GL_CALL(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, gl_filter));
    GL_CALL(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, gl_wrap));
    GL_CALL(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, gl_wrap));

    // GL_CALL(glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY, 16.0));
}

void texture_load(struct texture *texture, char *path) {
    int channels;

    unsigned char *stb_texture =
        stbi_load(path, &texture->size.x, &texture->size.y, &channels, 0);

    GLenum gl_format;

    if (channels == 4) {
        gl_format = GL_RGBA;
    } else {
        gl_format = GL_RGB;
    }

    texture_bind(texture);

    GL_CALL(glTexImage2D(GL_TEXTURE_2D, 0, gl_format, texture->size.x,
                         texture->size.y, 0, gl_format, GL_UNSIGNED_BYTE,
                         stb_texture));

    if (texture->mipmap_enabled) {
        texture_mipmap(texture);
    }

    stbi_image_free(stb_texture);
}
