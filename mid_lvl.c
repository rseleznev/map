#include "mid_lvl.h"
#include "low_lvl.h"
#include <time.h>
#include <stdlib.h>

Map* init_small_map(void);
void free_small_map(Map* map);
Map* init_big_map(int groups_amount);
Map* map_evolve(Map* small_map);

Table* init_table(int groups_amount);
void table_grow(Map* map, Table** old_table);
void table_split(Map* map, unsigned long hash);
void table_copy(Map* map, Table* from, Table* to);
void table_insert(Map* map, Table* table, unsigned long h1, unsigned long h2, char* key, char* value);
int table_has_key(Table* table, unsigned long h1, unsigned long h2, char* key);
void* table_get_key(Table* table, unsigned long h1, unsigned char h2, char* key);
int table_has_free_slots(Table* table);
int table_is_max_len(Table* table);

Group* init_group(void);
int group_try_insert(Group* group, unsigned char h2, char* key, char* value);
int group_has_key(Group* group, unsigned char h2, char* key);
void* group_get_key(Group* group, unsigned char h2, char* key);

int probe_group_for_insert(Table* table, int start_group_idx, unsigned h2, char* key, char* value);
int probe_group_has_key(Table* table, int start_group_idx, unsigned h2, char* key);

Map* init_small_map(void) {
    Group* group = init_group();

    Map* map = malloc(sizeof(Map));
    map->entries_len = 0;
    map->global_depth = 0;
    map->dir_ptr = (void*)group;
    map->dir_len = 0;
    map->hash_seed = (unsigned long)time(NULL) ^ ((unsigned long)clock() << 16);

    return map;
}

void free_small_map(Map* map) {
    Group* group = (Group*)map->dir_ptr;
    free(group);
    free(map);
}

Map* init_big_map(int groups_amount) {
    if (groups_amount > 1024) {
        // создаем несколько таблиц

        return NULL;
    }

    Table* table = init_table(groups_amount);
    Table** tables_arr = malloc(sizeof(Table*) * 1);
    tables_arr[0] = table;

    Directory* dir = malloc(sizeof(Directory));
    dir->tables = tables_arr;
    dir->len = 1;

    Map* map = malloc(sizeof(Map));
    map->entries_len = 0;
    map->global_depth = 0;
    map->dir_ptr = (void*)dir;
    map->dir_len = dir->len;
    map->hash_seed = (unsigned long)time(NULL) ^ ((unsigned long)clock() << 16);

    return map;
}

Map* map_evolve(Map* small_map) {
    Map* new_map = init_big_map(2); // мапа эволюционирует только из группы, поэтому будет достаточно минимальной большой мапы

    // Переносим данные
    Group* group = (Group*)small_map->dir_ptr;
    for (int i = 0; i < 8; i++) {
        char* key = group->slots[i].key;
        char* value = group->slots[i].value;

        unsigned long hash = hash_string(new_map->hash_seed, key);
        unsigned long h1 = (hash >> 7) & 0xFFFFFFFFFFFFFFFF;
        unsigned char h2 = (char)hash & (0xFF >> 1);

        Table* table = get_matching_table(new_map, hash);
        if (!table_has_free_slots(table)) {
            if (table_is_max_len(table)) {
                table_split(new_map, hash);                
            }
            else {
                table_grow(new_map, &table);
            }

            table = get_matching_table(new_map, hash);
        }
        table_insert(new_map, table, h1, h2, key, value);
    }
    free_small_map(small_map);

    return new_map;
}

Table* init_table(int groups_amount) {
    Group** groups_arr = malloc(sizeof(Group*) * groups_amount);

    for (int group_idx = 0; group_idx < groups_amount; group_idx++) {
        Group* group = init_group();
        groups_arr[group_idx] = group;
    }
    
    Table* table = malloc(sizeof(Table));
    table->len = groups_amount;
    table->local_depth = 0;
    table->free_slots_len = groups_amount * 7;
    table->groups = groups_arr;

    return table;
}

void table_grow(Map* map, Table** old_table) {
    int new_groups_amount = (*old_table)->len * 2;
    Table* new_table = init_table(new_groups_amount);
    table_copy(map, *old_table, new_table);
    *old_table = new_table;
}

void table_split(Map* map, unsigned long hash) {
    Table* table = get_matching_table(map, hash); // разделяемая таблица
    
    if (table->local_depth < map->global_depth) {
        // массив указателей уже расширен, нужно только создать новые таблицы
        
        // создаем 2 новые таблицы
        Table* new_table_1 = init_table(512);
        Table* new_table_2 = init_table(512);

        // вставляем ссылки на них в уже существующие указатели в директории
        Directory* dir = (Directory*)map->dir_ptr;
        dir->tables[get_table_idx(map, hash)] = new_table_1;
        dir->tables[get_table_idx(map, hash) + 1] = new_table_2;

        // global_depth не увеличиваем
        new_table_1->local_depth = map->global_depth;
        new_table_2->local_depth = map->global_depth;
    }
    else {
        // нужно расширить массив указателей
        
        // создаем новые таблицы
        Table* new_table_1 = init_table(512);
        Table* new_table_2 = init_table(512);

        // расширяем массив указателей в директории
        Directory* dir = (Directory*)map->dir_ptr;
        Table** old_tables_arr = dir->tables;
        int old_tables_len = dir->len;
        dir->len *= 2;
        Table** new_tables_arr = malloc(sizeof(Table*) * dir->len);

        // в новом массиве указателей ставим ссылки на старые таблицы
        for (int i = 0, j = 0; i < old_tables_len; i++) {
            if (i == get_table_idx(map, hash)) {
                // вместо разделяемой таблицы ставим указатели на новые таблицы
                new_tables_arr[j++] = new_table_1;
                new_tables_arr[j++] = new_table_2;
                
                continue;
            }
            
            // дублируем ссылки на таблицы, которые не меняются
            new_tables_arr[j++] = old_tables_arr[i];
            new_tables_arr[j++] = old_tables_arr[i];
        }

        free(old_tables_arr);
        dir->tables = new_tables_arr;
        map->global_depth++;
        map->dir_len = dir->len;

        new_table_1->local_depth = map->global_depth;
        new_table_2->local_depth = map->global_depth;
    }

    // переносим значения разделяемой таблицы
    for (int i = 0; i < 1024; i++) {
        
        Group* group = table->groups[i];
        for (int j = 0; j < 8; j++) {
            if (is_empty_slot(group, j) || is_dead_slot(group, j)) {
                continue;
            }
            
            char* key = group->slots[j].key;
            char* value = group->slots[j].key;

            unsigned long hash = hash_string(map->hash_seed, key);
            unsigned long h1 = (hash >> 7) & 0xFFFFFFFFFFFFFFFF;
            unsigned char h2 = (char)hash & (0xFF >> 1);

            Table* table = get_matching_table(map, hash);
            if (!table_has_free_slots(table)) {
                if (table_is_max_len(table)) {
                    table_split(map, hash);                
                }
                else {
                    table_grow(map, &table);
                }

                table = get_matching_table(map, hash);
            }
            table_insert(map, table, h1, h2, key, value);
        }
        free(group);
    }
    free(table->groups);
    free(table);
}

void table_copy(Map* map, Table* from, Table* to) {
    for (int i = 0; i < from->len; i++) {
        
        Group* group = from->groups[i];
        for (int j = 0; j < 8; j++) {
            if (is_empty_slot(group, j) || is_dead_slot(group, j)) {
                continue;
            }
            
            char* key = group->slots[j].key;
            char* value = group->slots[j].key;

            unsigned long hash = hash_string(map->hash_seed, key);
            unsigned long h1 = (hash >> 7) & 0xFFFFFFFFFFFFFFFF;
            unsigned char h2 = (char)hash & (0xFF >> 1);

            Table* table = get_matching_table(map, hash);
            if (!table_has_free_slots(table)) {
                if (table_is_max_len(table)) {
                    table_split(map, hash);                
                }
                else {
                    table_grow(map, &table);
                }

                table = get_matching_table(map, hash);
            }
            table_insert(map, table, h1, h2, key, value);
            // j--; // откатываем итератор, чтобы повторно пройтись по этому элементу  
        }
        free(group);
    }
    free(from->groups);
    free(from);
}

void table_insert(Map* map, Table* table, unsigned long h1, unsigned long h2, char* key, char* value) {
    Group* group = get_matching_group(table, h1);

    // пробуем вставить в данную группу
    int res = group_try_insert(group, h2, key, value);
    if (res == 0) {
        // вставили новый ключ
        
        map->entries_len++;
        table->free_slots_len--;
        
        return;
    }
    if (res == 1) {
        // обновили существующий ключ
        
        return;
    }

    // в данной группе нет места - пробируем след группы
    if (probe_group_for_insert(table, get_group_idx(table, h1), h2, key, value) == 0) {
        map->entries_len++;
        table->free_slots_len--;
        
        return;
    }

    printf("ERROR: table_insert: failed group probe \n "); // этого никогда не должно быть, т.к. выше все проверки сделаны
    return;
}

int table_has_key(Table* table, unsigned long h1, unsigned long h2, char* key) {
    Group* group = get_matching_group(table, h1);

    if (get_matching_slot_idx(group, h2, key) != -1) {
        return 1;
    }

    // надо проверить наличие свободных слотов в текущей группе

    if (probe_group_has_key(table, get_group_idx(table, h1), h2, key) == 0) {
        return 1;
    }

    return 0;
}

void* table_get_key(Table* table, unsigned long h1, unsigned char h2, char* key) {
    Group* group = get_matching_group(table, h1);

    int i = get_matching_slot_idx(group, h2, key); 
    if (i != -1 && i < 8) {
        if (group_has_empty_slot(group)) {
            return group->slots[i].value;
        }
        // надо пробировать следующие группы
    }

    return NULL;
}

int table_has_free_slots(Table* table) {
    return table->free_slots_len > 0;
}

int table_is_max_len(Table* table) {
    return table->len >= 1024;
}

Group* init_group(void) {
    Group* group = calloc(1, sizeof(Group));
    init_control_word(group);

    return group;
}

int group_try_insert(Group* group, unsigned char h2, char* key, char* value) {
    int slot_idx = get_matching_slot_idx(group, h2, key);
    if (slot_idx != -1) {
        // ключ не меняется, т.к. он уже совпадает
        group->slots[slot_idx].value = value;
        // контрольное слово не меняется, т.к. оно уже содержит h2 слота

        return 1;
    }

    slot_idx = get_first_available_slot_idx(group);
    if (slot_idx != -1) {
        group->slots[slot_idx].key = key;
        group->slots[slot_idx].value = value;
        update_control_word(group, slot_idx, h2);

        return 0;
    }

    return -1;
}

int group_has_key(Group* group, unsigned char h2, char* key) {
    if (get_matching_slot_idx(group, h2, key) != -1) {
        return 1;
    } else {
        return 0;
    }
}

int probe_group_for_insert(Table* table, int start_group_idx, unsigned h2, char* key, char* value) {
    int step = 1;
    int offset_value = step;

    while (step <= table->len) {
        Group* probe_group = table->groups[incr_idx_looped(start_group_idx, offset_value, table->len)];
        if (group_try_insert(probe_group, h2, key, value) == 0) {
            return 0;
        }

        step++;
        offset_value += step;
    }

    return -1;
}

int probe_group_has_key(Table* table, int start_group_idx, unsigned h2, char* key) {
    int step = 1;
    int offset_value = step;

    while (step <= table->len) {
        Group* probe_group = table->groups[incr_idx_looped(start_group_idx, offset_value, table->len)];
        if (group_has_key(probe_group, h2, key)) {
            return 0;
        }
        if (group_has_empty_slot(probe_group)) {
            return -1;
        }

        step++;
        offset_value += step;
    }

    return -1;
}