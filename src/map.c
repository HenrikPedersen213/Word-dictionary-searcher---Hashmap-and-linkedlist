
#include "map.h"
#include "defs.h"
#include "list.h"
#include <string.h>
typedef struct {
    const char* key;
    void* value;

} ht_entry;

struct map{
    list_t **buckets;
    size_t capacity;
    size_t length;
    cmp_fn cmp;
    hash64_fn hash;
};

#define INITIAL_CAPACITY 16

map_t *map_create(cmp_fn cmpfn, hash64_fn hashfn) {
    if (!cmpfn || !hashfn) return NULL;

    map_t* table = calloc(1, sizeof(map_t));
    if (!table) return NULL;

    table->cmp = cmpfn;
    table->hash = hashfn;
    table->capacity = INITIAL_CAPACITY;

    table->buckets = calloc(table->capacity, sizeof(list_t *));
    if (!table->buckets) {
        free(table);
        return NULL;
    }

    return table;
}

void map_destroy(map_t *map, free_fn val_freefn) {
    if (!map) return;

    for (size_t i = 0; i < map->capacity; i++) {
        list_t *bucket = map->buckets[i];
        if (!bucket) continue;

        list_iter_t *iter = list_createiter(bucket);
        while (list_hasnext(iter)) {
            ht_entry *entry = list_next(iter);

            free(entry->key);

            if (val_freefn)
                val_freefn(entry->value);

            free(entry);
        }

        list_destroyiter(iter);
        list_destroy(bucket, NULL);
    }

    free(map->buckets);
    free(map);
}

size_t map_length(map_t *map) {
    return map->length;
}

void *map_insert(map_t *map, void *key, size_t key_size, void *value) {
    if (!map || !key || !value) return NULL;

    size_t index = map->hash(key) % map->capacity;

    if (!map->buckets[index]) {
        map->buckets[index] = list_create(NULL);
        if (!map->buckets[index]) return NULL;
    }

    list_t *bucket = map->buckets[index];

    list_iter_t *iter = list_createiter(bucket);
    if (!iter) return NULL;

    while (list_hasnext(iter)) {
        ht_entry *entry = list_next(iter);

        if (map->cmp(entry->key, key) == 0) {
            void *old_value = entry->value;
            entry->value = value;
            list_destroyiter(iter);
            return old_value;
        }
    }

    list_destroyiter(iter);

    ht_entry *new_entry = malloc(sizeof(ht_entry));
    if (!new_entry) return NULL;

    void *key_copy = malloc(key_size);
    if (!key_copy) {
        free(new_entry);
        return NULL;
    }

    memcpy(key_copy, key, key_size);

    new_entry->key = key_copy;
    new_entry->value = value;

    list_addfirst(bucket, new_entry);

    map->length++;
    return NULL;
}

void *map_remove(map_t *map, void *key) {
    if (!map || !key) return NULL;

    size_t index = map->hash(key) % map->capacity;
    list_t *bucket = map->buckets[index];
    if (!bucket) return NULL;

    list_t *new_bucket = list_create(NULL);
    if (!new_bucket) return NULL;

    void *removed_value = NULL;

    list_iter_t *iter = list_createiter(bucket);
    if (!iter) {
        list_destroy(new_bucket, NULL);
        return NULL;
    }

    while (list_hasnext(iter)) {
        ht_entry *entry = list_next(iter);

        if (!removed_value && map->cmp(entry->key, key) == 0) {
            removed_value = entry->value;

            free(entry->key);
            free(entry);
            map->length--;
        } else {
            list_addlast(new_bucket, entry);
        }
    }

    list_destroyiter(iter);
    list_destroy(bucket, NULL);

    map->buckets[index] = new_bucket;

    return removed_value;
}
void *map_get(map_t *map, void *key) {
    if (!map || !key) return NULL;

    size_t index = map->hash(key) % map->capacity;

    list_t *bucket = map->buckets[index];
    if (!bucket) return NULL;

    list_iter_t *iter = list_createiter(bucket);
    if (!iter) return NULL;

    while (list_hasnext(iter)) {
        ht_entry *entry = list_next(iter);

        if (map->cmp(entry->key, key) == 0) {
            void *value = entry->value;
            list_destroyiter(iter);
            return value;
        }
    }

    list_destroyiter(iter);
    return NULL;

}



