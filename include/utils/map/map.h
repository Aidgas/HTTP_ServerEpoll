/* 
 * File:   map.h
 * Author: sk
 *
 * Created on 11 июня 2024 г., 18:17
 */

#ifndef MAP_H
#define MAP_H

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
    void *value;
    void (*funDestroyValue)(void*);
} MapNodePair_StrKey;

typedef struct {
    int64_t key;
    void *value;
    void (*funDestroyValue)(void*);
} MapNodePair_IntKey;

typedef struct {
    double key;
    void *value;
    void (*funDestroyValue)(void*);
} MapNodePair_RealKey;

typedef struct {
    uint32_t lenStrKey,  sizeStrKey;
    uint32_t lenIntKey,  sizeIntKey;
    uint32_t lenRealKey, sizeRealKey;
    MapNodePair_StrKey  **rowsStrKey;
    MapNodePair_IntKey  **rowsIntKey;
    MapNodePair_RealKey **rowsRealKey;
} MapNode;
    
typedef struct {
    uint32_t len;
    MapNode **nodes;
} Map;


typedef struct {
    Map *srcObj;
    uint32_t slotNumber, indexItemNumber;
    bool isFirstIteration;
} Map_StrIterator;

typedef struct {
    Map *srcObj;
    uint32_t slotNumber, indexItemNumber;
    bool isFirstIteration;
} Map_IntIterator;

typedef struct {
    Map *srcObj;
    uint32_t slotNumber, indexItemNumber;
    bool isFirstIteration;
} Map_RealIterator;

// Irerator for <rowsStrKey>
Map_StrIterator *map_StrIterator_Create(Map *srcObj);
void *map_StrIterator_GetNextValue(Map_StrIterator *it);
MapNodePair_StrKey *map_StrIterator_GetNext(Map_StrIterator *it);
bool map_StrIterator_Remove(Map_StrIterator *it);
void map_StrIterator_Reset(Map_StrIterator *it);
void map_StrIterator_Destroy(Map_StrIterator *it);

// Irerator for <rowsIntKey>
Map_IntIterator *map_IntIterator_Create(Map *srcObj);
void *map_IntIterator_GetNextValue(Map_IntIterator *it);
MapNodePair_IntKey *map_IntIterator_GetNext(Map_IntIterator *it);
bool map_IntIterator_Remove(Map_IntIterator *it);
void map_IntIterator_Reset(Map_IntIterator *it);
void map_IntIterator_Destroy(Map_IntIterator *it);

// Irerator for <rowsRealKey>
Map_RealIterator *map_RealIterator_Create(Map *srcObj);
void *map_RealIterator_GetNextValue(Map_RealIterator *it);
MapNodePair_RealKey *map_RealIterator_GetNext(Map_RealIterator *it);
bool map_RealIterator_Remove(Map_RealIterator *it);
void map_RealIterator_Reset(Map_RealIterator *it);
void map_RealIterator_Destroy(Map_RealIterator *it);


Map    *map_Create();
void    map_Destroy(Map *map);

bool    map_Set_StrKey(Map *map,  const char *key, void *value, void (*funDestroyValue)(void*));
bool    map_Set_IntKey(Map *map,  const int64_t key, void *value, void (*funDestroyValue)(void*));
bool    map_Set_RealKey(Map *map, const double key, void *value, void (*funDestroyValue)(void*));

MapNodePair_StrKey  *map_Get_StrKey(Map *map, const char *key);
MapNodePair_IntKey  *map_Get_IntKey(Map *map, int64_t key);
MapNodePair_RealKey *map_Get_RealKey(Map *map, double key);

void *map_GetValue_StrKey(Map *map, const char *key);
void *map_GetValue_IntKey(Map *map, int64_t key);
void *map_GetValue_RealKey(Map *map, double key);

bool map_Exist_StrKey(Map *map, const char *key);
bool map_Exist_IntKey(Map *map, int64_t key);
bool map_Exist_RealKey(Map *map, double key);

bool map_Remove_StrKey(Map *map, const char *key);
bool map_Remove_IntKey(Map *map, int64_t key);
bool map_Remove_RealKey(Map *map, double key);

void map_DebugPrint(Map *map);

uint32_t  map_GetTotalCount_StrKeys(Map *map);
uint32_t  map_GetTotalCount_IntKeys(Map *map);
uint32_t  map_GetTotalCount_RealKeys(Map *map);

uint32_t  map_GetTotalCount_AllKeys(Map *map);

#ifdef __cplusplus
}
#endif

#endif /* MAP_H */

