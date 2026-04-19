/* 
 * File:   map_i64_ref.h
 * Author: sk
 *
 * Created on 11 июня 2024 г., 18:17
 */

#ifndef MAP_I64_REF_H
#define MAP_I64_REF_H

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
    int64_t key;
    void *value;
    void (*funDestroyValue)(void*);
} MapI64RNodePair;

typedef struct {
    uint32_t len, size;
    MapI64RNodePair  **rows;
} MapI64RNode;
    
typedef struct {
    uint32_t len;
    MapI64RNode **nodes;
} MapI64R;

MapI64R  *mapI64Ref_Create();
void    mapI64Ref_Destroy(MapI64R *map);
bool    mapI64Ref_Set(MapI64R *map, int64_t key, void *value, void (*funDestroyValue)(void*));
MapI64RNodePair  *mapI64Ref_Get(MapI64R *map, int64_t key);

void *mapI64Ref_GetValue(MapI64R *map, int64_t key);
bool  mapI64Ref_Exist(MapI64R *map, int64_t key);
bool  mapI64Ref_Remove(MapI64R *map, int64_t key);
void  mapI64Ref_DebugPrint(MapI64R *map);

#ifdef __cplusplus
}
#endif

#endif /* MAP_I64_REF_H */

