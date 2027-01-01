#include "world_generation.h"

#include "chunk.h"
#include "noise.h"
#include <math.h>

static inline int block_index(int x, int y, int z) {
    return z * CHUNK_SIZE_Y * CHUNK_SIZE_X + y * CHUNK_SIZE_X + x;
}

static float mountain_function(float value, float mask_value) {
    return pow(value, 4); // * mask_value
}

// TODO: This is very messy
_Atomic(enum block_type) *
world_generation_chunk_terrain(struct vec3i chunk_position, int seed) {
    _Atomic(enum block_type) *blocks =
        malloc(sizeof(_Atomic(enum block_type)) * CHUNK_SIZE_X * CHUNK_SIZE_Y *
               CHUNK_SIZE_Z);

    struct vec3i chunk_block_position;
    vec3i_init(&chunk_block_position, chunk_position.x * CHUNK_SIZE_X,
               chunk_position.y * CHUNK_SIZE_Y,
               chunk_position.z * CHUNK_SIZE_Z);

    struct noise mountain_noise;
    noise_init(&mountain_noise, NOISE_TYPE_PERLIN, NOISE_FRACTAL_TYPE_FBM, seed,
               0.005, 5, 2, 0.5);
    float *mountain_values = noise_generate_upscaled_2d(
        &mountain_noise, chunk_block_position.x - 1, chunk_block_position.z - 1,
        CHUNK_SIZE_X + 2, CHUNK_SIZE_Z + 2, 4, 4);

    struct noise snow_noise;
    noise_init(&snow_noise, NOISE_TYPE_PERLIN, NOISE_FRACTAL_TYPE_NONE, seed,
               0.1, 1, 1, 1);
    float *snow_values = noise_generate_upscaled_2d(
        &snow_noise, chunk_block_position.x, chunk_block_position.z,
        CHUNK_SIZE_X, CHUNK_SIZE_Z, 4, 4);

    struct noise mountain_mask_noise;
    noise_init(&mountain_mask_noise, NOISE_TYPE_OPENSIMPLEX2S,
               NOISE_FRACTAL_TYPE_NONE, seed, 0.0005, 1, 1, 1);
    float *mountain_mask_values = noise_generate_upscaled_2d(
        &mountain_mask_noise, chunk_block_position.x, chunk_block_position.z,
        CHUNK_SIZE_X, CHUNK_SIZE_Z, 8, 8);

    struct noise cave_noise;
    noise_init(&cave_noise, NOISE_TYPE_OPENSIMPLEX2S, NOISE_FRACTAL_TYPE_NONE,
               seed, 0.02, 4, 8, 0.05);
    float *cave_values = noise_generate_upscaled_3d(
        &cave_noise, chunk_block_position.x, chunk_block_position.y,
        chunk_block_position.z, CHUNK_SIZE_X, CHUNK_SIZE_Y, CHUNK_SIZE_Z, 4, 4,
        4);

    for (int z = 0; z < CHUNK_SIZE_Z; z++) {
        int position_z = chunk_block_position.z + z;

        for (int x = 0; x < CHUNK_SIZE_X; x++) {
            int position_x = chunk_block_position.x + x;

            // float mountain_mask_noise_value =
            //     fmaxf(0, mountain_mask_values[z * CHUNK_SIZE_X + x] / 2) * 2;
            //
            // float height_value = mountain_mask_noise_value * 64;
            //
            // for (int y = 0; y < CHUNK_SIZE_Y; y++) {
            //     int position_y = chunk_block_position.y + y;
            //     if (position_y < height_value) {
            //         blocks[block_index(x, y, z)] = BLOCK_TYPE_STONE;
            //     } else {
            //         blocks[block_index(x, y, z)] = BLOCK_TYPE_EMPTY;
            //     }
            // }

            float mountain_noise_value =
                mountain_values[(z + 1) * (CHUNK_SIZE_X + 2) + (x + 1)] / 2 +
                0.5;

            float snow_noise_value = snow_values[z * CHUNK_SIZE_X + x];

            float mountain_mask_noise_value =
                fmaxf(0, mountain_mask_values[z * CHUNK_SIZE_X + x] / 2) * 2;

            float mountain_value =
                mountain_function(mountain_noise_value,
                                  mountain_mask_noise_value) *
                512;
            int dirt_depth = 8 - ceil(8 * mountain_noise_value);

            float x_delta = fabsf(
                mountain_function(
                    mountain_values[(z + 1) * (CHUNK_SIZE_X + 2) + x] / 2 + 0.5,
                    mountain_mask_noise_value) -
                mountain_function(
                    mountain_values[(z + 1) * (CHUNK_SIZE_X + 2) + (x + 2)] /
                            2 +
                        0.5,
                    mountain_mask_noise_value));
            float z_delta = fabsf(
                mountain_function(
                    mountain_values[z * (CHUNK_SIZE_X + 2) + (x + 1)] / 2 + 0.5,
                    mountain_mask_noise_value) -
                mountain_function(
                    mountain_values[(z + 2) * (CHUNK_SIZE_X + 2) + (x + 1)] /
                            2 +
                        0.5,
                    mountain_mask_noise_value));
            float steepness = fmaxf(x_delta, z_delta);

            for (int y = 0; y < CHUNK_SIZE_Y; y++) {
                int position_y = chunk_block_position.y + y;

                enum block_type type = BLOCK_TYPE_EMPTY;

                if (position_y <= ceil(mountain_value)) {
                    if (position_y < mountain_value - dirt_depth) {
                        type = BLOCK_TYPE_STONE;
                    } else if (position_y < mountain_value) {
                        type = BLOCK_TYPE_DIRT;
                    } else {
                        type = BLOCK_TYPE_GRASS;
                    }

                    if (steepness * mountain_noise_value > 0.006) {
                        type = BLOCK_TYPE_STONE;
                    }
                } else {
                    float snow_line = 0.7 + snow_noise_value * 0.03;

                    if (mountain_noise_value > snow_line) {
                        int snow_depth = (1 - steepness / 0.1) *
                                         ((mountain_noise_value - snow_line) /
                                          (1 - snow_line)) *
                                         30;

                        if (position_y <= ceil(mountain_value) + snow_depth) {
                            type = BLOCK_TYPE_SNOW;
                        }
                    }
                }

                blocks[block_index(x, y, z)] = type;
            }
        }
    }

    // free(height_values);
    free(cave_values);
    free(mountain_mask_values);
    free(snow_values);
    free(mountain_values);

    // better ore generation
    // use octaves and make noise generator abstraction
    // fnl_state cave_noise = fnlCreateState();
    // cave_noise.noise_type = FNL_NOISE_OPENSIMPLEX2S;
    // cave_noise.seed = seed;
    //
    // fnl_state coal_noise = fnlCreateState();
    // coal_noise.noise_type = FNL_NOISE_PERLIN;
    // coal_noise.seed = seed;
    //
    // fnl_state diamond_noise = fnlCreateState();
    // diamond_noise.noise_type = FNL_NOISE_OPENSIMPLEX2S;
    // diamond_noise.seed = seed + 1;
    //
    // for (int z = 0; z < CHUNK_SIZE_Z; z++) {
    //     for (int y = 0; y < CHUNK_SIZE_Y; y++) {
    //         for (int x = 0; x < CHUNK_SIZE_X; x++) {
    //             struct vec3i position = {chunk_block_position.x + x,
    //                                      chunk_block_position.y + y,
    //                                      chunk_block_position.z + z};
    //
    //             if (fnlGetNoise3D(&cave_noise, position.x * 2, position.y *
    //             2,
    //                               position.z * 2) > 0.3) {
    //                 blocks[block_index(x, y, z)] = BLOCK_TYPE_EMPTY;
    //             } else {
    //                 if (blocks[block_index(x, y, z)] == BLOCK_TYPE_STONE) {
    //                     if (fnlGetNoise3D(&cave_noise, position.x * 2,
    //                                       position.y * 2,
    //                                       position.z * 2) > 0.3) {
    //                         blocks[block_index(x, y, z)] = BLOCK_TYPE_EMPTY;
    //                     } else if (fnlGetNoise3D(&coal_noise, position.x *
    //                     20,
    //                                              position.y * 20,
    //                                              position.z * 20) > 0.6) {
    //                         blocks[block_index(x, y, z)] = BLOCK_TYPE_COAL;
    //                     } else if (fnlGetNoise3D(&diamond_noise,
    //                                              position.x * 20,
    //                                              position.y * 20,
    //                                              position.z * 20) > 0.91) {
    //                         blocks[block_index(x, y, z)] =
    //                         BLOCK_TYPE_DIAMOND;
    //                     }
    //                 } else if (blocks[block_index(x, y, z)] ==
    //                            BLOCK_TYPE_DIRT) {
    //                     if (fnlGetNoise3D(&cave_noise, position.x * 2,
    //                                       (position.y + 1) * 2,
    //                                       position.z * 2) > 0.3) {
    //                         blocks[block_index(x, y, z)] = BLOCK_TYPE_GRASS;
    //                     }
    //                 }
    //             }
    //         }
    //     }
    // }

    return blocks;
}
