/* 
 * File:   map_str_ref.h
 * Author: sk
 *
 * Created on 11 июня 2024 г., 18:17
 */

#ifndef MAP_STR_REF_H
#define MAP_STR_REF_H

#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include <string.h>
#include "../../global.h"
#include "../../utils/utils_string.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char *key;
    void *value;
    void (*funDestroyValue)(void*);
} MapSRNodePair;

typedef struct {
    uint32_t len, size;
    MapSRNodePair  **rows;
} MapSRNode;
    
typedef struct {
    uint32_t len;
    MapSRNode **nodes;
} MapSR;

typedef struct {
    MapSR *srcObj;
    uint32_t slotNumber, indexItemNumber;
    bool isFirstIteration;
} MapSR_Iterator;


MapSR_Iterator *mapStrRef_Iterator_Create(MapSR *srcObj);
void           *mapStrRef_Iterator_GetNextValue(MapSR_Iterator *it);
MapSRNodePair  *mapStrRef_Iterator_GetNext(MapSR_Iterator *it);
bool            mapStrRef_Iterator_Remove(MapSR_Iterator *it);
void            mapStrRef_Iterator_Reset(MapSR_Iterator *it);
void            mapStrRef_Iterator_Destroy(MapSR_Iterator *it);


MapSR          *mapStrRef_Create();
void            mapStrRef_Destroy(MapSR *map);
bool            mapStrRef_Set(MapSR *map, const char *key, void *value, void (*funDestroyValue)(void*));
MapSRNodePair  *mapStrRef_Get(MapSR *map, const char *key);

void           *mapStrRef_GetValue(MapSR *map, const char *key);
bool            mapStrRef_Exist(MapSR *map, const char *key);
bool            mapStrRef_Remove(MapSR *map, const char *key);
uint32_t        mapStrRef_GetTotalCount(MapSR *map);
void            mapStrRef_DebugPrint(MapSR *map);
void            mapStrRef_Clear(MapSR *map);

#ifdef __cplusplus
}
#endif

#endif /* MAP_STR_REF_H */

