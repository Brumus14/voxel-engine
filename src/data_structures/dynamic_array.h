#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

struct dynamic_array {
    int capacity;
    void *array;
    int element_count;
    int value_size;
};

void dynamic_array_init(struct dynamic_array *array, int data_size);
void dynamic_array_destroy(struct dynamic_array *array);
void *dynamic_array_get(struct dynamic_array *array, int index);
void dynamic_array_set(struct dynamic_array *array, int index,
                       const void *value);
void dynamic_array_insert_end(struct dynamic_array *array, const void *value);
// TODO: Add remove function to remove from any position then move end to
// removed position, or just move end to the position then decrement element
// count
void *dynamic_array_remove_end(struct dynamic_array *array);
void dynamic_array_clear(struct dynamic_array *array);
void dynamic_array_insert_set_end(struct dynamic_array *array, const void *set,
                                  int count);

#endif
