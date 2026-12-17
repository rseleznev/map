#include "map.h"
#include "models.h"
#include "mid_lvl.h"
#include "low_lvl.h"
#include <stdlib.h>

void* map_new(int len);
int map_len(void* map_ptr);
void map_set_key(void* map_ptr, char* key, char* value);
int map_has_key(void* map_ptr, char* key);
void* map_get_key(void* map_ptr, char* key);
void map_delete_key(void* map_ptr, char* key);

void* map_new(int len) {
    Map* map = NULL;
    
    if (len <= 8) {
        // создаем маленькую мапу с одной группой
        map = init_small_map();
    }
    else {
        int groups_amount = 2;
        while (1) {
            if (groups_amount * 7 <= len) {
                groups_amount *= 2;
                continue;
            }
            break;
        }

        map = init_big_map(groups_amount);    
    }

    return (void*)map;
}

int map_len(void* map_ptr) {
    if (map_ptr == NULL) {
        return -1;
    }
    
    Map* map = (Map*)map_ptr;
    return map->entries_len;
}

void map_set_key(void* map_ptr, char* key, char* value) {
    if (map_ptr == NULL) {
        return;
    }
    
    Map* map = (Map*)map_ptr;
    unsigned long hash = hash_string(map->hash_seed, key);
    unsigned long h1 = (hash >> 7) & 0xFFFFFFFFFFFFFFFF; // 57 старших битов
    unsigned char h2 = (char)hash & (0xFF >> 1); // 7 младших битов

    if (map->dir_len == 0) {
        // работаем напрямую с группой

        Group* group = (Group*)map->dir_ptr;
        int res = group_try_insert(group, h2, key, value);
        if (res == 0) {
            map->entries_len++;
            
            return;
        }
        if (res == 1) {
            return;
        }

        map = map_evolve(map);
    }

    while (1) {
        Table* table = get_matching_table(map, hash);
        if (table_try_insert(map, table, h1, h2, key, value) == 0) {
            return;
        }
        
        // нет свободных групп - увеличиваем таблицу
        if (table_grow(map, &table) == 0) {
            continue;
        }

        // таблица достигла максимума - делаем сплит
        table_split(map, hash);
    }
}

int map_has_key(void* map_ptr, char* key) {
    if (map_ptr == NULL) {
        return 0;
    }
    
    Map* map = (Map*)map_ptr;
    unsigned long hash = hash_string(map->hash_seed, key);
    unsigned long h1 = (hash >> 7) & 0xFFFFFFFFFFFFFFFF; // 57 старших битов
    unsigned char h2 = (char)hash & (0xFF >> 1); // 7 младших битов

    if (map->dir_len == 0) {
        Group* group = (Group*)map->dir_ptr;

        return group_has_key(group, h2, key);
    }

    Table* table = get_matching_table(map, hash);

    return table_has_key(table, h1, h2, key);
}

void* map_get_key(void* map_ptr, char* key) {
    if (map_ptr == NULL) {
        return 0;
    }

    Map* map = (Map*)map_ptr;
    unsigned long hash = hash_string(map->hash_seed, key);
    unsigned long h1 = (hash >> 7) & 0xFFFFFFFFFFFFFFFF; // 57 старших битов
    unsigned char h2 = (char)hash & (0xFF >> 1); // 7 младших битов

    if (map->dir_len == 0) {
        Group* group = (Group*)map->dir_ptr;

        return group_get_key(group, h2, key);
    }

    Table* table = get_matching_table(map, hash);

    return table_get_key(table, h1, h2, key);
}