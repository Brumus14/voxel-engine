#include "tilemap.h"

#include "texture_array.h"

void tilemap_init(struct tilemap *tilemap, char *texture_path,
                  enum texture_array_filter texture_filter, bool mipmap_enabled,
                  float anisotropic_level, int tile_width, int tile_height) {
    texture_array_init(&tilemap->texture, texture_filter,
                       TEXTURE_ARRAY_WRAP_REPEAT);
    // TODO: Maybe add a way to specify this?
    tilemap->texture.mipmap_enabled = mipmap_enabled;
    tilemap->texture.anisotropic_level = anisotropic_level;
    tilemap->texture.mipmap_level_filter =
        TEXTURE_ARRAY_MIPMAP_LEVEL_FILTER_LINEAR;

    texture_array_load(&tilemap->texture, texture_path, tile_width,
                       tile_height);

    tilemap->tiles_width = tilemap->texture.tiles_width;
    tilemap->tiles_height = tilemap->texture.tiles_height;

    tilemap->tile_width = tile_width;
    tilemap->tile_height = tile_height;
    tilemap->width = tilemap->tile_width * tilemap->tiles_width;
    tilemap->height = tilemap->tile_height * tilemap->tiles_height;
}

void tilemap_destroy(struct tilemap *tilemap) {
    texture_array_destroy(&tilemap->texture);
}

struct rectangle tilemap_get_tile_rectangle(struct tilemap *tilemap,
                                            int tile_index) {
    struct rectangle rectangle;

    int tile_x = tile_index % tilemap->tiles_width;
    int tile_y = tile_index / tilemap->tiles_width;

    rectangle.x = (float)(tile_x * tilemap->tile_width) / tilemap->width;
    rectangle.y = (float)(tile_y * tilemap->tile_height) / tilemap->height;
    rectangle.width = (float)tilemap->tile_width / tilemap->width;
    rectangle.height = (float)tilemap->tile_height / tilemap->height;

    return rectangle;
}

void tilemap_bind(struct tilemap *tilemap) {
    texture_array_bind(&tilemap->texture);
}
