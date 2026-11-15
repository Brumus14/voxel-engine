#include "texture_array.h"

#include "stb_image.h"
#include "../util/gl.h"

static GLenum to_gl_filter(enum texture_array_filter filter) {
    switch (filter) {
    case TEXTURE_ARRAY_FILTER_LINEAR:
        return GL_LINEAR;
    case TEXTURE_ARRAY_FILTER_NEAREST:
        return GL_NEAREST;
    default:
        fprintf(stderr, "texture filter not recognised\n");
        return GL_NEAREST;
    }
}

static GLenum to_gl_wrap(enum texture_array_wrap wrap) {
    switch (wrap) {
    case TEXTURE_ARRAY_WRAP_BORDER:
        return GL_CLAMP_TO_BORDER;
    case TEXTURE_ARRAY_WRAP_REPEAT:
        return GL_REPEAT;
    default:
        fprintf(stderr, "texture wrap not recognised\n");
        return GL_CLAMP_TO_BORDER;
    }
}

static GLenum
to_gl_mipmap_filter(enum texture_array_filter filter,
                    enum texture_array_mipmap_level_filter level_filter) {
    switch (filter) {
    case TEXTURE_ARRAY_FILTER_NEAREST:
        switch (level_filter) {
        case TEXTURE_ARRAY_MIPMAP_LEVEL_FILTER_NEAREST:
            return GL_NEAREST_MIPMAP_NEAREST;
        case TEXTURE_ARRAY_MIPMAP_LEVEL_FILTER_LINEAR:
            return GL_NEAREST_MIPMAP_LINEAR;
        default:
            return GL_NEAREST_MIPMAP_LINEAR;
        }
    case TEXTURE_ARRAY_FILTER_LINEAR:
        switch (level_filter) {
        case TEXTURE_ARRAY_MIPMAP_LEVEL_FILTER_NEAREST:
            return GL_LINEAR_MIPMAP_NEAREST;
        case TEXTURE_ARRAY_MIPMAP_LEVEL_FILTER_LINEAR:
            return GL_LINEAR_MIPMAP_LINEAR;
        default:
            return GL_LINEAR_MIPMAP_LINEAR;
        }
    default:
        return GL_LINEAR_MIPMAP_LINEAR;
    }
}

void texture_array_init(struct texture_array *texture,
                        enum texture_array_filter filter,
                        enum texture_array_wrap wrap) {
    GL_CALL(glGenTextures(1, &texture->gl_id));
    texture->filter = filter;
    texture->wrap = wrap;
    texture->mipmap_enabled = false;
    texture->anisotropic_level = 0.0;
}

void texture_array_destroy(struct texture_array *texture) {
    GL_CALL(glDeleteTextures(1, &texture->gl_id));
}

void texture_array_bind(struct texture_array *texture) {
    GL_CALL(glActiveTexture(GL_TEXTURE0));
    GL_CALL(glBindTexture(GL_TEXTURE_2D_ARRAY, texture->gl_id));

    GLenum gl_filter = to_gl_filter(texture->filter);
    GLenum gl_wrap = to_gl_wrap(texture->wrap);

    if (texture->mipmap_enabled) {
        GLenum gl_mipmap_filter =
            to_gl_mipmap_filter(texture->filter, texture->mipmap_level_filter);

        GL_CALL(glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER,
                                gl_mipmap_filter));
    } else {
        GL_CALL(glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER,
                                gl_filter));
    }

    GL_CALL(
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, gl_filter));
    GL_CALL(glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, gl_wrap));
    GL_CALL(glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, gl_wrap));

    if (texture->anisotropic_level > 0.0) {
        GL_CALL(glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY,
                                texture->anisotropic_level));
    }
}

void texture_array_load(struct texture_array *texture, char *path,
                        int tile_width, int tile_height) {
    int channels;

    int texture_width;
    int texture_height;

    unsigned char *texture_data =
        stbi_load(path, &texture_width, &texture_height, &channels, 0);

    texture->width = tile_width;
    texture->height = tile_height;
    texture->tiles_width = texture_width / tile_width;
    texture->tiles_height = texture_height / tile_height;
    texture->layer_count = texture->tiles_width * texture->tiles_height;

    GLenum gl_format;
    GLenum gl_internal_format;

    if (channels == 4) {
        gl_format = GL_RGBA;
        gl_internal_format = GL_RGBA8;
    } else {
        gl_format = GL_RGB;
        gl_internal_format = GL_RGB8;
    }

    texture_array_bind(texture);

    int mipmap_levels = 1;

    if (texture->mipmap_enabled) {
        mipmap_levels = (int)floor(log2(tile_width)) + 1;
    }

    GL_CALL(glTexStorage3D(GL_TEXTURE_2D_ARRAY, mipmap_levels,
                           gl_internal_format, texture->width, texture->height,
                           texture->layer_count));

    GL_CALL(glPixelStorei(GL_UNPACK_ALIGNMENT, 1));
    GL_CALL(glPixelStorei(GL_UNPACK_ROW_LENGTH,
                          texture->tiles_width * texture->width));

    for (int y = 0; y < texture->tiles_height; y++) {
        for (int x = 0; x < texture->tiles_width; x++) {
            int layer = y * texture->tiles_width + x;

            GL_CALL(glPixelStorei(GL_UNPACK_SKIP_PIXELS, x * texture->width));
            GL_CALL(glPixelStorei(GL_UNPACK_SKIP_ROWS, y * texture->height));

            GL_CALL(glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer,
                                    texture->width, texture->height, 1,
                                    gl_format, GL_UNSIGNED_BYTE, texture_data));
        }
    }

    GL_CALL(glPixelStorei(GL_UNPACK_ALIGNMENT, 4));
    GL_CALL(glPixelStorei(GL_UNPACK_ROW_LENGTH, 0));
    GL_CALL(glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0));
    GL_CALL(glPixelStorei(GL_UNPACK_SKIP_ROWS, 0));

    if (texture->mipmap_enabled) {
        GL_CALL(glGenerateMipmap(GL_TEXTURE_2D_ARRAY));
    }

    stbi_image_free(texture_data);
}
