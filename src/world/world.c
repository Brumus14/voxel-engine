#include "world.h"

#include <math.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../math/math_util.h"
#include "../util/stopwatch.h"
#include "chunk.h"
#include "block.h"
#include "worker.h"
#include "../util/log.h"
#include "../util/direction.h"
#include "../util/gl.h"

// Hash function from:
// https://matthias-research.github.io/pages/publications/tetraederCollision.pdf
unsigned int chunks_hash_function(void *key) {
    struct vec3i *position = key;
    unsigned int hx = position->x * 73856093;
    unsigned int hy = position->y * 19349663;
    unsigned int hz = position->z * 83492791;
    return hx ^ hy ^ hz;
}

static inline bool chunks_key_compare_function(void *key_a, void *key_b) {
    struct vec3i *a = key_a;
    struct vec3i *b = key_b;

    return (a->x == b->x && a->y == b->y && a->z == b->z);
}

void world_init(struct world *world) {
    hash_map_init(&world->chunks, CHUNKS_BUCKET_COUNT, sizeof(struct vec3i),
                  sizeof(struct chunk), chunks_hash_function,
                  chunks_key_compare_function);

    // TODO: Is it possible to be storing struct chunk * instead?
    dynamic_array_init(&world->chunks_terrain_generated, sizeof(struct vec3i));
    mutex_init(&world->chunks_terrain_generated_mutex);

    dynamic_array_init(&world->chunks_mesh_needed, sizeof(struct vec3i));

    dynamic_array_init(&world->chunks_mesh_generated, sizeof(struct vec3i));
    mutex_init(&world->chunks_mesh_generated_mutex);

    dynamic_array_init(&world->chunks_to_draw, sizeof(struct vec3i));
    dynamic_array_init(&world->chunks_invalid_neighbors, sizeof(struct vec3i));
    dynamic_array_init(&world->chunks_buffers_needed, sizeof(struct vec3i));
    dynamic_array_init(&world->unloaded_chunks, sizeof(struct vec3i));

    tilemap_init(&world->tilemap, "res/textures/atlas.png",
                 TEXTURE_ARRAY_FILTER_NEAREST, true, 8.0, 16, 16);

    // MINECRAFT TEXTURES
    // tilemap_init(&world->tilemap, "res/textures/minecraft.png",
    //              TEXTURE_ARRAY_FILTER_NEAREST, true, 8.0, 16, 16);

    world->seed = random_int();

    thread_pool_init(&world->workers, WORLD_WORKER_COUNT);

    shader_program_from_files(&world->shader_program, "res/shaders/voxel.vert",
                              "res/shaders/voxel.frag");
    shader_program_bind_attribute(&world->shader_program, 0, "position");
    shader_program_link(&world->shader_program);

    shader_program_use(&world->shader_program);

    uniform_variable_init(&world->chunk_position_uniform,
                          &world->shader_program, "chunk_position",
                          UNIFORM_VARIABLE_TYPE_FLOAT_3);
}

void world_destroy(struct world *world) {
    shader_program_destroy(&world->shader_program);
    thread_pool_destroy(&world->workers);
    tilemap_destroy(&world->tilemap);
    dynamic_array_destroy(&world->unloaded_chunks);
    dynamic_array_destroy(&world->chunks_buffers_needed);
    dynamic_array_destroy(&world->chunks_invalid_neighbors);
    dynamic_array_destroy(&world->chunks_to_draw);
    mutex_destroy(&world->chunks_mesh_generated_mutex);
    dynamic_array_destroy(&world->chunks_mesh_generated);
    dynamic_array_destroy(&world->chunks_mesh_needed);
    mutex_destroy(&world->chunks_terrain_generated_mutex);
    dynamic_array_destroy(&world->chunks_terrain_generated);

    unsigned int i = 0;
    struct hash_map_node *node = NULL;

    while (hash_map_iterate(&world->chunks, &i, &node)) {
        struct chunk *chunk = node->value;
        chunk_destroy(chunk);
    }

    hash_map_destroy(&world->chunks);
}

void load_chunk(struct world *world, struct vec3i position,
                enum chunk_type type, bool neighbor_load) {
    // Check not already loaded
    struct chunk *loaded_chunk = hash_map_get(&world->chunks, &position);

    if (loaded_chunk) {
        if (neighbor_load) {
            loaded_chunk->neighbor_load_count++;
        }

        if (loaded_chunk->type > type) {
            loaded_chunk->type = type;

            // TODO: add to mesh generated queue then iterate through to draw
            if (loaded_chunk->type == CHUNK_TYPE_FULL &&
                atomic_load(&loaded_chunk->mesh_state) ==
                    CHUNK_MESH_STATE_UNGENERATED) {
                atomic_store(&loaded_chunk->mesh_state,
                             CHUNK_MESH_STATE_NEEDED);
                dynamic_array_insert_end(&world->chunks_mesh_needed,
                                         &loaded_chunk->position);
            }

            if (type == CHUNK_TYPE_FULL) {
                WORLD_LOG({
                    printf("Changed type ");
                    vec3i_print(position);
                    putchar('\n');
                });
            }
        }

        return;
    }

    struct chunk *new_chunk = malloc(sizeof(struct chunk));
    chunk_init(new_chunk, position, type);

    if (neighbor_load) {
        new_chunk->neighbor_load_count++;
    }

    hash_map_put(&world->chunks, &new_chunk->position, new_chunk);
    struct chunk *chunk = hash_map_get(&world->chunks, &new_chunk->position);

    if (type == CHUNK_TYPE_FULL) {
        WORLD_LOG({
            printf("Loaded ");
            vec3i_print(position);
            putchar('\n');
        });
    }

    atomic_store(&chunk->blocks_state, CHUNK_BLOCKS_STATE_NEEDED);

    struct worker_generate_chunk_terrain_args *args =
        malloc(sizeof(struct worker_generate_chunk_terrain_args));
    args->chunk = chunk;
    args->chunks_terrain_generated = &world->chunks_terrain_generated;
    args->chunks_terrain_generated_mutex =
        &world->chunks_terrain_generated_mutex;
    args->seed = world->seed;

    atomic_fetch_add(&chunk->ref_count, 1);
    // TODO: Change to distance of chunk from player
    float priority = 0;
    thread_pool_schedule(&world->workers, worker_generate_chunk_terrain, args,
                         priority);

    WORLD_LOG({
        printf("Scheduled terrain task ");
        vec3i_print(chunk->position);
        putchar('\n');
    });
}

void world_load_chunk(struct world *world, struct vec3i position) {
    load_chunk(world, position, CHUNK_TYPE_FULL, false);

    for (int i = 0; i < 6; i++) {
        struct vec3i neighbor_position = vec3i_add(position, DIRECTIONS[i]);
        load_chunk(world, neighbor_position, CHUNK_TYPE_TERRAIN, true);
    }
}

// remove chunks from chunks to generate if have moved out of render distance
// before generated
void world_unload_chunk(struct world *world, struct vec3i position) {
    // // Store in unloaded list maybe?
    // // struct chunk *chunk = hash_map_remove(&world->chunks, &position);
    // struct chunk *chunk = hash_map_get(&world->chunks, &position);
    //
    // if (!chunk || chunk->type != CHUNK_TYPE_FULL) {
    //     return;
    // }
    //
    // WORLD_LOG({
    //     printf("Unloading ");
    //     vec3i_print(position);
    //     putchar('\n');
    // });
    //
    // atomic_store(&chunk->unloaded, true);
    //
    // for (int i = 0; i < 6; i++) {
    //     struct vec3i neighbor_position = vec3i_add(position, DIRECTIONS[i]);
    //
    //     struct chunk *neighbor =
    //         hash_map_get(&world->chunks, &neighbor_position);
    //
    //     if (!neighbor) {
    //         continue;
    //     }
    //
    //     neighbor->neighbor_load_count--;
    //
    //     if (neighbor->type == CHUNK_TYPE_TERRAIN &&
    //         neighbor->neighbor_load_count == 0) {
    //         atomic_store(&neighbor->unloaded, true);
    //     }
    // }
}

bool world_is_chunk_loaded(struct world *world, struct vec3i position) {
    return hash_map_get(&world->chunks, &position) != NULL;
}

bool get_chunk_neighbors(struct world *world, struct vec3i position,
                         struct chunk **neighbors) {
    for (int i = 0; i < 6; i++) {
        struct vec3i neighbor_position = vec3i_add(position, DIRECTIONS[i]);

        neighbors[i] = hash_map_get(&world->chunks, &neighbor_position);

        if (!neighbors[i]) {
            // This shouldn't be reachable
            return false;
        }

        if (atomic_load(&neighbors[i]->unloaded)) {
            neighbors[i] = NULL;
            continue;
        }

        if (atomic_load(&neighbors[i]->blocks_state) !=
            CHUNK_BLOCKS_STATE_GENERATED) {
            return false;
        }
    }

    return true;
}

static inline void update_chunk(struct world *world, struct chunk *chunk,
                                struct vec3d player_position) {
    if (atomic_load(&chunk->unloaded)) {
        if (atomic_load(&chunk->ref_count) == 0) {
            dynamic_array_insert_end(&world->unloaded_chunks, &chunk->position);
        }

        return;
    }

    // Maybe move this inside chunk
    struct vec3i chunk_block_position =
        vec3i_product(chunk->position,
                      (struct vec3i){CHUNK_SIZE_X, CHUNK_SIZE_Y, CHUNK_SIZE_Z});

    bool expected_buffers_stale = true;
    if (atomic_load(&chunk->mesh_state) == CHUNK_MESH_STATE_GENERATED &&
        atomic_compare_exchange_strong(&chunk->buffers_stale,
                                       &expected_buffers_stale, false)) {
        chunk_update_buffers(chunk);

        chunk->visible = true;
    }
}

// Merge update and draw so not multiple iterations
// It seems really inefficient to iterate over all chunks?
void world_update(struct world *world, struct vec3d player_position) {
    mutex_lock(&world->chunks_terrain_generated_mutex);

    for (int i = 0; i < world->chunks_terrain_generated.element_count; i++) {
        struct vec3i *chunk_position =
            dynamic_array_get(&world->chunks_terrain_generated, i);
        struct chunk *chunk = hash_map_get(&world->chunks, chunk_position);

        if (chunk->type == CHUNK_TYPE_FULL &&
            atomic_load(&chunk->mesh_state) == CHUNK_MESH_STATE_UNGENERATED) {
            atomic_store(&chunk->mesh_state, CHUNK_MESH_STATE_NEEDED);
            dynamic_array_insert_end(&world->chunks_mesh_needed,
                                     &chunk->position);
        } else {
            atomic_fetch_sub(&chunk->ref_count, 1);
        }
    }

    dynamic_array_clear(&world->chunks_terrain_generated);
    mutex_unlock(&world->chunks_terrain_generated_mutex);

    for (int i = 0; i < world->chunks_mesh_needed.element_count; i++) {
        struct vec3i *chunk_position =
            dynamic_array_get(&world->chunks_mesh_needed, i);
        struct chunk *chunk = hash_map_get(&world->chunks, chunk_position);

        struct vec3i chunk_block_position = vec3i_product(
            chunk->position,
            (struct vec3i){CHUNK_SIZE_X, CHUNK_SIZE_Y, CHUNK_SIZE_Z});

        struct chunk *neighbors[6] = {NULL, NULL, NULL, NULL, NULL, NULL};
        bool neighbors_valid =
            get_chunk_neighbors(world, chunk->position, neighbors);

        if (!neighbors_valid) {
            dynamic_array_insert_end(&world->chunks_invalid_neighbors,
                                     &chunk->position);
        } else {
            struct worker_generate_chunk_mesh_args *args =
                malloc(sizeof(struct worker_generate_chunk_mesh_args));
            args->chunk = chunk;
            args->chunks_mesh_generated = &world->chunks_mesh_generated;
            args->chunks_mesh_generated_mutex =
                &world->chunks_mesh_generated_mutex;
            memcpy(args->neighbors, neighbors, sizeof(struct chunk *) * 6);

            for (int i = 0; i < 6; i++) {
                atomic_fetch_add(&neighbors[i]->ref_count, 1);
            }

            atomic_fetch_add(&chunk->ref_count, 1);
            float priority =
                pow(chunk_block_position.x - player_position.x, 2) +
                pow(chunk_block_position.y - player_position.y, 2) +
                pow(chunk_block_position.z - player_position.z, 2);
            thread_pool_schedule(&world->workers, worker_generate_chunk_mesh,
                                 args, priority);

            WORLD_LOG({
                printf("Scheduled mesh task ");
                vec3i_print(chunk->position);
                putchar('\n');
            });
        }
    }

    dynamic_array_clear(&world->chunks_mesh_needed);

    for (int i = 0; i < world->chunks_invalid_neighbors.element_count; i++) {
        struct vec3i *chunk_position =
            dynamic_array_get(&world->chunks_invalid_neighbors, i);
        struct chunk *chunk = hash_map_get(&world->chunks, chunk_position);
        dynamic_array_insert_end(&world->chunks_mesh_needed, &chunk->position);
    }

    dynamic_array_clear(&world->chunks_invalid_neighbors);

    mutex_lock(&world->chunks_mesh_generated_mutex);

    // Maybe have two arrays and swap to minimise time locking mutex
    for (int i = 0; i < world->chunks_mesh_generated.element_count; i++) {
        struct vec3i *chunk_position =
            dynamic_array_get(&world->chunks_mesh_generated, i);

        dynamic_array_insert_end(&world->chunks_buffers_needed, chunk_position);
    }

    dynamic_array_clear(&world->chunks_mesh_generated);
    mutex_unlock(&world->chunks_mesh_generated_mutex);

    for (int i = 0; i < world->chunks_buffers_needed.element_count; i++) {
        struct vec3i *chunk_position =
            dynamic_array_get(&world->chunks_buffers_needed, i);
        struct chunk *chunk = hash_map_get(&world->chunks, chunk_position);

        chunk_update_buffers(chunk);
        chunk->visible = true;
        dynamic_array_insert_end(&world->chunks_to_draw, chunk_position);
    }

    dynamic_array_clear(&world->chunks_buffers_needed);
}

void world_prepare_draw(struct world *world) {
    tilemap_bind(&world->tilemap);
    shader_program_use(&world->shader_program);
}

void world_draw(struct world *world, struct camera *camera) {
    for (int i = 0; i < world->chunks_to_draw.element_count; i++) {
        struct vec3i *chunk_position =
            dynamic_array_get(&world->chunks_to_draw, i);
        struct chunk *chunk = hash_map_get(&world->chunks, chunk_position);

        struct vec3d chunk_size = {CHUNK_SIZE_X, CHUNK_SIZE_Y, CHUNK_SIZE_Z};
        struct vec3d chunk_origin =
            vec3d_product(vec3d_from_vec3i(chunk->position), chunk_size);
        struct vec3d chunk_center =
            vec3d_add(chunk_origin, vec3d_scalar_multiply(chunk_size, 0.5));

        if (camera_is_sphere_in_frustum(camera, chunk_center,
                                        sqrt(pow(CHUNK_SIZE_X, 2) +
                                             pow(CHUNK_SIZE_Y, 2) +
                                             pow(CHUNK_SIZE_Z, 2)))) {
            chunk_draw(chunk, &world->chunk_position_uniform);
        }
    }
}

enum block_type world_get_block(struct world *world, struct vec3i position) {
    // rename to chunks loaded
    struct vec3i chunk_position = {floor_div(position.x, CHUNK_SIZE_X),
                                   floor_div(position.y, CHUNK_SIZE_Y),
                                   floor_div(position.z, CHUNK_SIZE_Z)};

    struct chunk *chunk = hash_map_get(&world->chunks, &chunk_position);

    if (!chunk) {
        return BLOCK_TYPE_EMPTY;
    }

    struct vec3i block_chunk_position = {mod(position.x, CHUNK_SIZE_X),
                                         mod(position.y, CHUNK_SIZE_Y),
                                         mod(position.z, CHUNK_SIZE_Z)};

    return chunk_get_block(chunk, block_chunk_position);
}

void world_set_block(struct world *world, enum block_type type,
                     struct vec3i position) {
    struct vec3i chunk_position = {floor_div(position.x, CHUNK_SIZE_X),
                                   floor_div(position.y, CHUNK_SIZE_Y),
                                   floor_div(position.z, CHUNK_SIZE_Z)};

    struct chunk *chunk = hash_map_get(&world->chunks, &chunk_position);

    if (!chunk) {
        return;
    }

    struct vec3i block_chunk_position = {mod(position.x, CHUNK_SIZE_X),
                                         mod(position.y, CHUNK_SIZE_Y),
                                         mod(position.z, CHUNK_SIZE_Z)};

    chunk_set_block(chunk, block_chunk_position, type);

    dynamic_array_insert_end(&world->chunks_mesh_needed, &chunk->position);

    // Change to invalid then worker checks if neighbor needs regenerating
    // too
    if (block_chunk_position.x == 0 ||
        block_chunk_position.x == CHUNK_SIZE_X - 1) {
        enum direction direction =
            block_chunk_position.x == 0 ? DIRECTION_NEG_X : DIRECTION_POS_X;
        struct vec3i neighbor_position =
            vec3i_add(chunk_position, DIRECTIONS[direction]);
        struct chunk *neighbor =
            hash_map_get(&world->chunks, &neighbor_position);

        if (neighbor) {
            atomic_store(&neighbor->mesh_state, CHUNK_MESH_STATE_NEEDED);
            dynamic_array_insert_end(&world->chunks_mesh_needed,
                                     &neighbor->position);
        }
    }

    if (block_chunk_position.y == 0 ||
        block_chunk_position.y == CHUNK_SIZE_Y - 1) {
        enum direction direction =
            block_chunk_position.y == 0 ? DIRECTION_NEG_Y : DIRECTION_POS_Y;
        struct vec3i neighbor_position =
            vec3i_add(chunk_position, DIRECTIONS[direction]);
        struct chunk *neighbor =
            hash_map_get(&world->chunks, &neighbor_position);

        if (neighbor) {
            atomic_store(&neighbor->mesh_state, CHUNK_MESH_STATE_NEEDED);
            dynamic_array_insert_end(&world->chunks_mesh_needed,
                                     &neighbor->position);
        }
    }

    if (block_chunk_position.z == 0 ||
        block_chunk_position.z == CHUNK_SIZE_Z - 1) {
        enum direction direction =
            block_chunk_position.z == 0 ? DIRECTION_NEG_Z : DIRECTION_POS_Z;
        struct vec3i neighbor_position =
            vec3i_add(chunk_position, DIRECTIONS[direction]);
        struct chunk *neighbor =
            hash_map_get(&world->chunks, &neighbor_position);

        if (neighbor) {
            atomic_store(&neighbor->mesh_state, CHUNK_MESH_STATE_NEEDED);
            dynamic_array_insert_end(&world->chunks_mesh_needed,
                                     &neighbor->position);
        }
    }
}
