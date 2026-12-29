#ifndef MAP_MID_LVL_H
#define MAP_MID_LVL_H

#include "models.h"

Map* init_small_map(void);
void free_small_map(Map* map);
Map* init_big_map(int groups_amount);
Map* map_evolve(Map* small_map);
void map_insert(Map* map, unsigned long hash, char* key, char* value);

#endif