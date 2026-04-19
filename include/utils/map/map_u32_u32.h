/* 
 * File:   map_u32_u32.h
 * Author: sk
 *
 * Created on 11 июня 2024 г., 18:17
 */

#ifndef MAP_U32_U32_H
#define MAP_U32_U32_H

#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include "../../global.h"
#include "../../utils/utils.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t key;
    uint32_t value;
} MapU32U32NodePair;

typedef struct {
    uint32_t len, size;
    MapU32U32NodePair  **rows;
} MapU32U32Node;
    
typedef struct {
    uint32_t len;
    MapU32U32Node **nodes;
} MapU32U32;

MapU32U32 *mapU32U32_Create();
void    mapU32U32_Destroy(MapU32U32 *map);
bool    mapU32U32_Set(MapU32U32 *map, uint32_t key, uint32_t value);

MapU32U32NodePair  *mapU32U32_Get(MapU32U32 *map, uint32_t key);

bool mapU32U32_GetValue(MapU32U32 *map, uint32_t key, uint32_t *value);
bool mapU32U32_Exist(MapU32U32 *map, uint32_t key);
bool mapU32U32_Remove(MapU32U32 *map, uint32_t key);
void mapU32U32_DebugPrint(MapU32U32 *map);

#ifdef __cplusplus
}
#endif

#endif /* MAP_U32_U32_H */

