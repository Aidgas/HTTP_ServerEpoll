/* 
 * File:   map_str_str.h
 * Author: sk
 *
 * Created on 11 июня 2024 г., 18:17
 */

#ifndef MAP_STR_STR_H
#define MAP_STR_STR_H

#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include "../../global.h"
#include "../../utils/utils_string.h"
#include "../../utils/utils.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char *key;
    char *value;
} MapSSNodePair;

typedef struct {
    uint32_t len, size;
    MapSSNodePair  **rows;
} MapSSNode;
    
typedef struct {
    uint32_t len;
    MapSSNode **nodes;
} MapSS;

typedef struct {
    MapSS *srcObj;
    uint32_t slotNumber, indexItemNumber;
    bool isFirstIteration;
} MapSS_Iterator;


MapSS_Iterator *mapStrStr_Iterator_Create(MapSS *srcObj);
char *mapStrStr_Iterator_GetNextValue(MapSS_Iterator *it);
MapSSNodePair *mapStrStr_Iterator_GetNext(MapSS_Iterator *it);
bool mapStrStr_Iterator_Remove(MapSS_Iterator *it);
void mapStrStr_Iterator_Reset(MapSS_Iterator *it);
void mapStrStr_Iterator_Destroy(MapSS_Iterator *it);

MapSS  *mapStrStr_Create();
void    mapStrStr_Destroy(MapSS *map);
bool    mapStrStr_Set(MapSS *map, const char *key, const char *value);
MapSSNodePair *mapStrStr_Get(MapSS *map, const char *key);

char *mapStrStr_GetStr(MapSS *map, const char *key);
bool  mapStrStr_Exist(MapSS *map, const char *key);
bool  mapStrStr_Remove(MapSS *map, const char *key);
void  mapStrStr_DebugPrint(MapSS *map);

#ifdef __cplusplus
}
#endif

#endif /* MAP_STR_STR_H */

