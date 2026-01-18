#ifndef HASHMAP_H
#define HASHMAP_H

struct HashmapEntry {
    const char *key;
    void *value;
    struct HashmapEntry *next;
};

struct Hashmap{
   struct HashmapEntry **table;
   int capacity;
   int size; 
};

struct Hashmap* hashmap_create(int capacity);
void hashmap_free(struct Hashmap* map);
void* hashmap_insert(struct Hashmap* map, const char *key, void *value);
void* hashmap_remove(struct Hashmap* map, const char *key);
void *hashmap_get(struct Hashmap* map, const char *key);

#endif