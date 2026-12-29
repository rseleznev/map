#ifndef MAP_MID_LVL_H
#define MAP_MID_LVL_H

#include "models.h"

Map* init_small_map(void);
Map* init_big_map(int groups_amount);
Map* map_evolve(Map* small_map);
void map_insert(Map* map, unsigned long hash, char* key, char* value);

int table_has_key(Table* table, unsigned long h1, unsigned long h2, char* key);
void* table_get_key(Table* table, unsigned long h1, unsigned char h2, char* key);

int group_try_insert(Group* group, unsigned char h2, char* key, char* value);
int group_has_key(Group* group, unsigned char h2, char* key);
void* group_get_key(Group* group, unsigned char h2, char* key);

#endif