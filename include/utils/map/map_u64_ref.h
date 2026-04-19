/* 
 * File:   map_i64_ref.h
 * Author: sk
 *
 * Created on 10 ноября 2024 г., 06:17
 */

#ifndef MAP_U64_REF_H
#define MAP_U64_REF_H

#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include <string.h>

#include "../../global.h"
//#include "../../utils/utils.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint64_t key;
    void *value;
    void (*funDestroyValue)(void*);
} MapU64RNodePair;

typedef struct {
    uint32_t len, size;
    MapU64RNodePair  **rows;
} MapU64RNode;
    
typedef struct {
    uint32_t len;
    MapU64RNode **nodes;
} MapU64R;

MapU64R  *mapU64Ref_Create();
void    mapU64Ref_Destroy(MapU64R *map);
bool    mapU64Ref_Set(MapU64R *map, uint64_t key, void *value, void (*funDestroyValue)(void*));
MapU64RNodePair  *mapU64Ref_Get(MapU64R *map, uint64_t key);

void *mapU64Ref_GetValue(MapU64R *map, uint64_t key);
bool  mapU64Ref_Exist(MapU64R *map, uint64_t key);
bool  mapU64Ref_Remove(MapU64R *map, uint64_t key);
void  mapU64Ref_DebugPrint(MapU64R *map);

#ifdef __cplusplus
}
#endif

#endif /* MAP_U64_REF_H */

