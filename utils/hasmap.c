#include <string.h>
#include <stdlib.h>

#include "inc/hashmap.h"

// djb2 hash function
static unsigned int hash(const char *key, int capacity) {
    unsigned long hash = 5381;
    int c;

    while ((c = *key++)) {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }
    return hash % capacity;
}

struct Hashmap *hashmap_create(int capacity) {
    struct Hashmap* map = malloc(sizeof(struct Hashmap));
    if(!map) {
        return NULL;
    }

    map->capacity = capacity;
    map->size = 0;
    map->table = malloc(capacity * sizeof(struct HashmapEntry*));
    if(!map->table) {
        free(map);
        return NULL;
    }

    for (size_t i = 0; i < capacity; i++) {
        map->table[i] = NULL;
    }

    return map;
}

void hashmap_free(struct Hashmap* map) {
    if(!map) {
        return;
    }

    for(int i = 0; i < map->capacity; i++) {
        struct HashmapEntry * entry = map->table[i];
        while(entry) {
            struct HashmapEntry *temp = entry;
            entry = entry->next;
            if(temp->value) {
                free(temp->value);  // Assuming value is dynamically allocated
            }
            free(temp);
        }
    }

    free(map->table);
    free(map);
}

void* hashmap_insert(struct Hashmap* map, const char *key, void *value) {
    if(!map || !key) {
        return NULL;
    }

    void* origin = (void*)-1;
    unsigned int index = hash(key, map->capacity);
    struct HashmapEntry *entry = map->table[index];
    while(entry) {
        if(strcmp(entry->key, key) == 0) {
            origin = entry->value;
            entry->value = value;
        }
        entry = entry->next;
    }

    entry = malloc(sizeof(struct HashmapEntry));
    if(!entry) {
        return NULL;
    }

    entry->key = key;
    entry->value = value;

    entry->next = map->table[index];
    map->table[index] = entry;

    map->size++;
    return origin;
}

void *hashmap_get(struct Hashmap* map, const char *key) {
    if(!map || !key) {
        return NULL;
    }

    unsigned int index = hash(key , map->capacity);
    struct HashmapEntry *entry = map->table[index];
    while(entry) {
        if(strcmp(entry->key, key) == 0) {
            return entry->value;
        }
        entry = entry->next;
    }
    return NULL;
}

void *hashmap_remove(struct Hashmap* map, const char* key) {
    if(!map || !key) {
        return NULL;
    }

    unsigned int index = hash(key, map->capacity);
    struct HashmapEntry *entry = map->table[index];
    struct HashmapEntry *prev = NULL;
    while(entry) {
        if(strcmp(entry->key, key) == 0) {
            if(prev) {
                prev->next = entry->next;
            } else {
                map->table[index] = entry->next;
            }
            void *value = entry->value;
            free(entry);
            map->size--;
            return value;
        }
        prev = entry;
        entry = entry->next;
    }

    return NULL;
}