#include "worker.h"
#include "block.h"
#include "chunk.h"
#include "world_generation.h"
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include "../util/log.h"
#include "../math/math_util.h"
#include "../util/stopwatch.h"

void *worker_generate_chunk_terrain(void *arg) {
    struct worker_generate_chunk_terrain_args *args = arg;
    struct chunk *chunk = args->chunk;
    struct dynamic_array *chunks_terrain_generated =
        args->chunks_terrain_generated;
    struct mutex *chunks_terrain_generated_mutex =
        args->chunks_terrain_generated_mutex;
    int seed = args->seed;

    if (atomic_load(&chunk->unloaded)) {
        atomic_fetch_sub(&chunk->ref_count, 1);
        return NULL;
    }

    atomic_store(&chunk->blocks_state, CHUNK_BLOCKS_STATE_GENERATING);

    struct stopwatch s;
    stopwatch_start(&s);
    _Atomic(enum block_type) *new_blocks =
        world_generation_chunk_terrain(chunk->position, seed);
    stopwatch_end(&s);
    // printf("time: %fms\n", stopwatch_time(&s) * 1000);

    _Atomic(enum block_type) *old_blocks =
        atomic_exchange(&chunk->blocks, new_blocks);
    free(old_blocks);

    WORLD_LOG({
        printf("Generated terrain ");
        vec3i_print(chunk->position);
        putchar('\n');
    });

    atomic_store(&chunk->blocks_state, CHUNK_BLOCKS_STATE_GENERATED);

    mutex_lock(chunks_terrain_generated_mutex);
    dynamic_array_insert_end(chunks_terrain_generated, &chunk->position);
    mutex_unlock(chunks_terrain_generated_mutex);

    // atomic_fetch_sub(&chunk->ref_count, 1);
    return NULL;
}

void *worker_generate_chunk_mesh(void *arg) {
    struct worker_generate_chunk_mesh_args *args = arg;
    struct chunk *chunk = args->chunk;
    struct dynamic_array *chunks_mesh_generated = args->chunks_mesh_generated;
    struct mutex *chunks_mesh_generated_mutex =
        args->chunks_mesh_generated_mutex;
    struct chunk **neighbors = args->neighbors;

    if (atomic_load(&chunk->unloaded)) {
        for (int i = 0; i < 6; i++) {
            if (neighbors[i]) {
                atomic_fetch_sub(&neighbors[i]->ref_count, 1);
            }
        }

        atomic_fetch_sub(&chunk->ref_count, 1);
        return NULL;
    }

    atomic_store(&chunk->mesh_state, CHUNK_MESH_STATE_GENERATING);

    chunk_generate_mesh(chunk, neighbors);

    WORLD_LOG({
        printf("Generated mesh ");
        vec3i_print(chunk->position);
        putchar('\n');
    });

    atomic_store(&chunk->mesh_state, CHUNK_MESH_STATE_GENERATED);
    atomic_store(&chunk->buffers_stale, true);

    for (int i = 0; i < 6; i++) {
        if (neighbors[i]) {
            atomic_fetch_sub(&neighbors[i]->ref_count, 1);
        }
    }

    mutex_lock(chunks_mesh_generated_mutex);
    dynamic_array_insert_end(chunks_mesh_generated, &chunk->position);
    mutex_unlock(chunks_mesh_generated_mutex);

    // atomic_fetch_sub(&chunk->ref_count, 1);
    return NULL;
}
