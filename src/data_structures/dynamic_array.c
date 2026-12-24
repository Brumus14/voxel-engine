#include "dynamic_array.h"

#include <stdlib.h>
#include <string.h>

#define GROWTH_FACTOR 2

void dynamic_array_init(struct dynamic_array *array, int data_size) {
    array->capacity = 1;
    array->array = malloc(array->capacity * data_size);
    array->element_count = 0;
    array->value_size = data_size;
}

void dynamic_array_destroy(struct dynamic_array *array) {
    free(array->array);
}

void *dynamic_array_get(struct dynamic_array *array, int index) {
    return (unsigned char *)array->array + index * array->value_size;
}

void dynamic_array_set(struct dynamic_array *array, int index,
                       const void *data) {
    // Use indexing maybe?
    memcpy((unsigned char *)array->array + index * array->value_size, data,
           array->value_size);
}

void dynamic_array_insert_end(struct dynamic_array *array, const void *data) {
    array->element_count++;

    // Grow array
    if (array->element_count > array->capacity) {
        array->capacity *= GROWTH_FACTOR; // Growth factor might be decimal
        array->array =
            realloc(array->array, array->capacity * array->value_size);
    }

    memcpy((unsigned char *)array->array +
               (array->element_count - 1) * array->value_size,
           data, array->value_size);
}

// Should this shrink the array?
// Should this return removed value?
// This isnt very safe
void *dynamic_array_remove_end(struct dynamic_array *array) {
    array->element_count--;
    return (unsigned char *)array->array +
           array->element_count * array->value_size;
}

void dynamic_array_clear(struct dynamic_array *array) {
    array->element_count = 0;
}

void dynamic_array_insert_set_end(struct dynamic_array *array, const void *set,
                                  int count) {
    for (int i = 0; i < count; i++) {
        dynamic_array_insert_end(array, (const unsigned char *)set +
                                            array->value_size * i);
    }
}
