#ifndef MAP_MID_LVL_H
#define MAP_MID_LVL_H

#include "models.h"

Map* init_small_map(void);
void free_small_map(Map* map);
Map* init_big_map(int groups_amount);
Map* map_evolve(Map* small_map);

int table_try_insert(Map* map, Table* table, unsigned long h1, unsigned long h2, char* key, char* value);
int table_has_key(Table* table, unsigned long h1, unsigned long h2, char* key);
void* table_get_key(Table* table, unsigned long h1, unsigned char h2, char* key);
int group_try_insert(Group* group, unsigned char h2, char* key, char* value);
int group_has_key(Group* group, unsigned char h2, char* key);
void* group_get_key(Group* group, unsigned char h2, char* key);

Table* init_table(int groups_amount);
int table_grow(Map* map, Table** old_table);
void table_split(Map* map, unsigned long hash);
void table_copy(Map* map, Table* from, Table* to);

Group* init_group(void);
int probe_group_for_insert(Table* table, int start_group_idx, unsigned h2, char* key, char* value);
int probe_group_has_key(Table* table, int start_group_idx, unsigned h2, char* key);

#endif