#ifndef RENDERER_H
#define RENDERER_H

#include "glad/glad.h"

enum draw_mode {
    DRAW_MODE_TRIANGLES = 0,
};

enum polygon_mode {
    POLYGON_MODE_FILL = 0,
    POLYGON_MODE_LINE,
};

enum index_type {
    INDEX_TYPE_UNSIGNED_INT = 0,
    INDEX_TYPE_UNSIGNED_SHORT,
    INDEX_TYPE_UNSIGNED_BYTE,
};

void renderer_init();
void renderer_clear_buffers();
void renderer_clear_depth_buffer();
void renderer_set_clear_colour(float red, float green, float blue, float alpha);
void renderer_set_viewport(int x, int y, int width, int height);
void renderer_draw_elements(enum draw_mode mode, unsigned int count,
                            enum index_type type);
void renderer_draw_instanced(enum draw_mode mode, unsigned int start_index,
                             unsigned int index_count,
                             unsigned int instance_count);
void renderer_set_polygon_mode(enum polygon_mode mode);

#endif
