/* 
 * File:   map_i64_ref.h
 * Author: sk
 *
 * Created on 11 июня 2024 г., 18:17
 */

#ifndef MAP_I32_REF_H
#define MAP_I32_REF_H

#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include "../../global.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t key;
    void *value;
    void (*funDestroyValue)(void*);
} MapI32RNodePair;

typedef struct {
    uint32_t len, size;
    MapI32RNodePair  **rows;
} MapI32RNode;
    
typedef struct {
    uint32_t len;
    MapI32RNode **nodes;
} MapI32R;

typedef struct {
    MapI32R *srcObj;
    uint32_t slotNumber, indexItemNumber;
    bool isFirstIteration;
} MapI32R_Iterator;


MapI32R_Iterator *mapI32Ref_Iterator_Create(MapI32R *srcObj);
void *mapI32Ref_Iterator_GetNextValue(MapI32R_Iterator *it);
bool mapI32Ref_Iterator_Remove(MapI32R_Iterator *it);
void mapI32Ref_Iterator_Reset(MapI32R_Iterator *it);
void mapI32Ref_Iterator_Destroy(MapI32R_Iterator *it);


MapI32R  *mapI32Ref_Create();
void      mapI32Ref_Destroy(MapI32R *map);
bool      mapI32Ref_Set(MapI32R *map, int32_t key, void *value, void (*funDestroyValue)(void*));
MapI32RNodePair  *mapI32Ref_Get(MapI32R *map, int32_t key);

void     *mapI32Ref_GetValue(MapI32R *map, int32_t key);
bool      mapI32Ref_Exist(MapI32R *map, int32_t key);
bool      mapI32Ref_Remove(MapI32R *map, int32_t key);
uint32_t  mapI32Ref_GetTotalCount(MapI32R *map);
void      mapI32Ref_DebugPrint(MapI32R *map);

#ifdef __cplusplus
}
#endif

#endif /* MAP_I32_REF_H */

