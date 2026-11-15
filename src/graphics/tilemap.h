#ifndef TILEMAP_H
#define TILEMAP_H

#include "../graphics/texture_array.h"
#include "../math/rectangle.h"

struct tilemap {
    struct texture_array texture;
    int width;
    int height;
    int tiles_width;
    int tiles_height;
    int tile_width;
    int tile_height;
};

void tilemap_init(struct tilemap *tilemap, char *texture_path,
                  enum texture_array_filter texture_filter, bool mipmap_enabled,
                  float anisotropic_level, int tile_width, int tile_height);
void tilemap_destroy(struct tilemap *tilemap);
void tilemap_mipmap(struct tilemap *tilemap);
struct rectangle tilemap_get_tile_rectangle(struct tilemap *tilemap,
                                            int tile_index);
void tilemap_bind(struct tilemap *tilemap);

#endif
