#include "low_lvl.h"
// #include <stdio.h>
// #include <stdlib.h>
#include <string.h>
#include <mmintrin.h>

// публичные функции
Table* get_matching_table(Map* map, unsigned long hash);
int get_table_idx(Map* map, unsigned long hash);
Group* get_matching_group(Table* table, unsigned long h1);
int get_group_idx(Table* table, unsigned long h1);
int get_matching_slot_idx(Group* group, unsigned char h2, char* key);
int get_first_available_slot_idx(Group* group);
int group_has_empty_slot(Group* group);
int is_empty_slot(Group* group, int slot_idx);
int is_dead_slot(Group* group, int slot_idx);

void init_control_word(Group* group);
void update_control_word(Group* group, int slot_idx, unsigned char new_part);

unsigned long hash_string(unsigned long seed, char* str);
int incr_idx_looped(int start_idx, int incr_amount, int loop_len);

// приватные функции
static unsigned int get_bitmap(unsigned long control_word, unsigned char mask);
static char convert_long_to_bitmap(unsigned long l);
unsigned long get_control_word_mask_wout_part(int part_idx);
unsigned char get_control_word_part(unsigned long control_word, int part_idx);

static const unsigned char empty_slot = (unsigned char)128;
static const unsigned char dead_slot = (unsigned char)254;

/*
==================
ПУБЛИЧНЫЕ ФУНКЦИИ
==================
*/

Table* get_matching_table(Map* map, unsigned long hash) {
    Directory* dir = (Directory*)(map->dir_ptr);
    Table* table = NULL;

    if (map->global_depth == 0) {
        table = dir->tables[0];
    }
    else {
        table = dir->tables[get_table_idx(map, hash)];
    }

    return table;
}

int get_table_idx(Map* map, unsigned long hash) {
    return (int)hash >> (64 - map->global_depth);
}

Group* get_matching_group(Table* table, unsigned long h1) {
    return table->groups[get_group_idx(table, h1)];
}

int get_group_idx(Table* table, unsigned long h1) {
    return (int)h1 & (table->len-1);
}

int get_matching_slot_idx(Group* group, unsigned char h2, char* key) {
    unsigned int bitmap = get_bitmap(group->control_word, h2); // все слоты, подходящие по h2
    if (bitmap == 0) {
        return -1;
    }

    int i = 7 - (__builtin_ctz(bitmap));
    while (i > 0 && i <= 7) {
        if (strcmp((char*)group->slots[i].key, key) == 0) {
            return i;
        }

        bitmap = (bitmap >> (8 - i)) << (8 - i); // отрезаем первый единичный бит справа
        if (bitmap == 0) {
            return -1;
        }
        i = 7 - (__builtin_ctz(bitmap));
    }

    return -1;
}

int get_first_available_slot_idx(Group* group) {
    unsigned int bitmap = get_bitmap(group->control_word, empty_slot); // все свободные слоты
    if (bitmap != 0) {
        return (7 - __builtin_ctz(bitmap));
    }

    // if (!group->spreaded) {
    //     bitmap = get_bitmap(group->control_word, (unsigned char)254); // все удаленные слоты
    //     if (bitmap != 0) {
    //         return __builtin_ctz((unsigned int)bitmap);
    //     }
    // }

    return -1;
}

int group_has_empty_slot(Group* group) {
    unsigned int bitmap = get_bitmap(group->control_word, empty_slot);
    if (bitmap == 0) {
        return 0;
    }

    return 1;
}

int is_empty_slot(Group* group, int slot_idx) {
    if (get_control_word_part(group->control_word, slot_idx) == empty_slot) {
        return 1;
    }
    
    return 0;
}

int is_dead_slot(Group* group, int slot_idx) {
    if (get_control_word_part(group->control_word, slot_idx) == dead_slot) {
        return 1;
    }
    
    return 0;
}

void init_control_word(Group* group) {
    __m64 vector = _mm_set1_pi8(empty_slot);

    unsigned long value = _m_to_int64(vector);
    group->control_word = value;
}

void update_control_word(Group* group, int slot_idx, unsigned char new_part) {
    unsigned long control_word_new_part = ((unsigned long)new_part << 56) >> 8*slot_idx;
    unsigned long old_value_mask = get_control_word_mask_wout_part(slot_idx);
    unsigned long control_word_old_part = group->control_word & old_value_mask;

    group->control_word = control_word_new_part | control_word_old_part;
}

unsigned long hash_string(unsigned long seed, char* str) {
    unsigned long h = seed ^ 0x9E3779B97F4A7C15UL;

    for (size_t i = 0; i < strlen(str); i++) {
        h ^= (unsigned long)str[i];
        h *= 1099511628211UL;
        h ^= h >> 33;
    }

    return h;
}

/*
    Подбор следующего индекса пробирования с закольцовкой
    Дано:
        [x, {start_idx}, x, x]
        start_idx = 1
        incr_amount = 9 (нужно сместиться на 9)
        loop_len = 4 (длина массива 4)

    Результат:
        next_idx = 2
*/
int incr_idx_looped(int start_idx, int incr_amount, int loop_len) {
    int next_idx = start_idx + incr_amount;
    if (incr_amount > loop_len) {
        int m = incr_amount / loop_len;
        incr_amount -= loop_len * m;
        next_idx = start_idx + incr_amount;
    }

    while (next_idx >= loop_len) {
        int curr_cycle_left = (loop_len-1) - start_idx; // сколько осталось до конца массива [x, x, {start_idx}, x] - осталось 1
        int next_cycle = incr_amount - curr_cycle_left; // закольцовываемся в начало массива {встаем сюда}[x, x, x, x]
        next_idx = 0 + --next_cycle;
    }

    return next_idx;
}

/*
    ==================
    ПРИВАТНЫЕ ФУНКЦИИ
    ==================
*/

// Возвращает битовую карту вхождения mask в контрольное слово
static unsigned int get_bitmap(unsigned long control_word, unsigned char mask) {
    __m64 vector = _m_from_int64(control_word);
    __m64 vector_mask = _mm_set1_pi8(mask);
    __m64 cmp = _mm_cmpeq_pi8(vector, vector_mask);

    unsigned long value = _m_to_int64(cmp);
    unsigned char bitmap = convert_long_to_bitmap(value);

    return (unsigned int)bitmap;
}

// Переводит 64-битную карту в 8-битную
// 11111111 00000000 00000000 00000000 11111111 11111111 00000000 11111111 -> 10001101
static char convert_long_to_bitmap(unsigned long l) {
    unsigned char bit8 = (unsigned char)(l >> 56) & (unsigned char)128;
    unsigned char bit7 = (unsigned char)(l >> 48) & (unsigned char)64;
    unsigned char bit6 = (unsigned char)(l >> 40) & (unsigned char)32;
    unsigned char bit5 = (unsigned char)(l >> 32) & (unsigned char)16;
    unsigned char bit4 = (unsigned char)(l >> 24) & (unsigned char)8;
    unsigned char bit3 = (unsigned char)(l >> 18) & (unsigned char)4;
    unsigned char bit2 = (unsigned char)(l >> 8) & (unsigned char)2;
    unsigned char bit1 = (unsigned char)(l & 1);

    char res = 0xFF;
    res &= bit8 | bit7 | bit6 | bit5 | bit4 | bit3 | bit2 | bit1;

    return res;
}

unsigned long get_control_word_mask_wout_part(int part_idx) {
    unsigned long mask = 0;
    unsigned char byte_mask = 0xFF;
    int masking_byte = 0;

    for (int p = 56; p >= 0; p -= 8) {
        if (masking_byte++ == part_idx) {
            continue;
        }
        
        mask |= (unsigned long)byte_mask << p;
    }

    return mask;
}

unsigned char get_control_word_part(unsigned long control_word, int part_idx) {
    return (unsigned char)(control_word >> (7 - part_idx) * 8);
}