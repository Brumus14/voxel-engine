#ifndef WORLD_H
#define WORLD_H

#include "../data_structures/hash_map.h"
#include "../data_structures/dynamic_array.h"
#include "../util/thread_pool.h"
#include "../math/vec3.h"
#include "../graphics/tilemap.h"
#include "../graphics/uniform_variable.h"
#include "chunk.h"

#define WORLD_WORKER_COUNT 8
#define CHUNKS_BUCKET_COUNT 32768

struct world {
    struct hash_map chunks;
    // Rename to chunks to remove
    struct dynamic_array unloaded_chunks;
    struct tilemap tilemap;
    int seed;
    struct thread_pool workers;
    struct shader_program shader_program;

    struct uniform_variable chunk_position_uniform;
    struct uniform_variable render_uniform;
    struct uniform_variable chunk_uniform;
    struct uniform_variable tilemap_width_uniform;
    struct uniform_variable tilemap_height_uniform;
    struct uniform_variable tilemap_tiles_width_uniform;
    struct uniform_variable tilemap_tiles_height_uniform;
    struct uniform_variable tilemap_tile_width_uniform;
    struct uniform_variable tilemap_tile_height_uniform;
    struct uniform_variable tilemap_margin_uniform;
    struct uniform_variable tilemap_spacing_uniform;
};

void world_init(struct world *world);
void world_destroy(struct world *world);
void world_load_chunk(struct world *world, struct vec3i position);
void world_unload_chunk(struct world *world, struct vec3i position);
bool world_is_chunk_loaded(struct world *world, struct vec3i position);
void world_update(struct world *world, struct vec3d player_position);
void world_prepare_draw(struct world *world);
void world_draw(struct world *world, struct camera *camera);
enum block_type world_get_block(struct world *world, struct vec3i position);
void world_set_block(struct world *world, enum block_type type,
                     struct vec3i position);

#endif
