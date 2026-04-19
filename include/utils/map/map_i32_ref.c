#include "map_i32_ref.h"
 
#define MAP_NODES_START_LEN            1
#define MAP_NODES_ROWS_START_SIZE      10

static uint32_t __hashInt32(int32_t a, uint32_t size) {
    if (size == 1) {
        return 0;
    }
    
    a = (a+0x7ed55d16) + (a<<12);
    a = (a^0xc761c23c) ^ (a>>19);
    a = (a+0x165667b1) + (a<<5);
    a = (a+0xd3a2646c) ^ (a<<9);
    a = (a+0xfd7046c5) + (a<<3);
    a = (a^0xb55a4f09) ^ (a>>16);
    return abs(a % size);
}

static MapI32RNodePair *__nodePairCreate(int32_t key, void *value, void (*funDestroyValue)(void*))
{
    MapI32RNodePair *result  = g_Mallocf(sizeof(MapI32RNodePair));
    result->key              = key;
    result->value            = value;
    result->funDestroyValue  = funDestroyValue;
    return result;
}

static void __nodePairDestroy(MapI32RNodePair *npair)
{
    if (npair == NULL) {
        return;
    }
    
    if (npair->value != NULL && npair->funDestroyValue != NULL) {
        npair->funDestroyValue(npair->value);
    }
    free(npair);
}

static MapI32RNode *__nodeCreate()
{
    MapI32RNode *result      = g_Mallocf(sizeof(MapI32RNode));
    result->len    = 0;
    result->size   = 0;
    result->rows   = NULL;
    return result;
}

static void __nodeDestroy(MapI32RNode *node)
{
    if (node == NULL) {
        return;
    }
    
    for (uint32_t i = 0; i < node->len; i++) {
        __nodePairDestroy(node->rows[i]);
    }
    
    free(node->rows);
    free(node);
}

static bool __nodeAddIntKey(MapI32RNode *node, MapI32RNodePair *add)
{
    if (node == NULL) {
        return false;
    }
    
    if (node->size == 0) {
        node->rows = g_Mallocf(MAP_NODES_ROWS_START_SIZE * sizeof(void*));
        node->rows[ node->len++ ] = add;
        node->size = MAP_NODES_ROWS_START_SIZE;
    }
    else {
        if (node->len + 1 > node->size) {
            node->size += 10;
            node->rows = g_Reallocf(node->rows, node->size * sizeof(void*));
        }

        node->rows[ node->len++ ] = add;
    }
    
    return true;
}

static void __expandMap(MapI32R *map)
{
    uint32_t newSize = map->len;

    if( map->len < 10 ) {
        newSize *= 2;
    }
    else if( map->len < 200 ) {
        newSize += newSize / 3;
    }
    else {
        newSize += 50;
    }

    uint32_t i, j, hash;
    MapI32RNode **newNodes = g_Mallocf(newSize * sizeof(void*));

    for (i = 0; i < newSize; i++) {
        newNodes[i] = NULL;
    }

    // Копирование старых данных
    for (i = 0; i < map->len; i++) {
        if (map->nodes[i] != NULL) {
            for (j = 0; j < map->nodes[i]->len; j++) {
                // Новый hash для newSize
                hash = __hashInt32(map->nodes[i]->rows[j]->key, newSize);

                if (newNodes[hash] == NULL) {
                    newNodes[hash] = __nodeCreate();
                }

                __nodeAddIntKey(newNodes[hash], map->nodes[i]->rows[j]);
            }
            
            if (map->nodes[i]->rows != NULL) {
                free(map->nodes[i]->rows);
            }
            
            free(map->nodes[i]);
        }
    }

    free(map->nodes);
    map->nodes = newNodes;
    map->len   = newSize;
}

//------------------------------------------------------------------------------
MapI32R_Iterator *mapI32Ref_Iterator_Create(MapI32R *srcObj)
{
    MapI32R_Iterator *result  = g_Mallocf(sizeof(MapI32R_Iterator));
    result->srcObj            = srcObj;
    result->slotNumber        = 0;
    result->indexItemNumber   = 0;
    result->isFirstIteration  = true;
    
    return result;
}

void *mapI32Ref_Iterator_GetNextValue(MapI32R_Iterator *it)
{
    if (   it == NULL
        || it->srcObj == NULL
        || it->srcObj->len == 0
        || it->slotNumber > it->srcObj->len - 1
        || it->srcObj->nodes[it->slotNumber]->len == 0
    ) {
        return NULL;
    }
    
    if (it->isFirstIteration) {
        it->isFirstIteration = false;
    }
    else {
        it->indexItemNumber++;
    }
        
    if (it->indexItemNumber > it->srcObj->nodes[it->slotNumber]->len - 1) {
        it->indexItemNumber = 0;
        it->slotNumber++;
    }

    if (it->slotNumber > it->srcObj->len - 1) {
        return NULL;
    }
    
    if (it->srcObj->nodes[it->slotNumber]->len == 0) {
        return NULL;
    }
    
    return it->srcObj->nodes[it->slotNumber]->rows[ it->indexItemNumber ]->value;
}

bool mapI32Ref_Iterator_Remove(MapI32R_Iterator *it)
{
    if (   it == NULL
        || it->srcObj == NULL
        || it->srcObj->len == 0
        || it->slotNumber > it->srcObj->len - 1
        || it->srcObj->nodes[it->slotNumber]->len == 0
        || it->indexItemNumber > it->srcObj->nodes[it->slotNumber]->len - 1
    ) {
        return false;
    }
    
    __nodePairDestroy(it->srcObj->nodes[it->slotNumber]->rows[it->indexItemNumber]);

    memmove(   &(it->srcObj->nodes[it->slotNumber]->rows[it->indexItemNumber])
             , &(it->srcObj->nodes[it->slotNumber]->rows[it->indexItemNumber + 1])
             , (it->srcObj->nodes[it->slotNumber]->len - (it->indexItemNumber + 1)) * sizeof(void*));

    it->srcObj->nodes[it->slotNumber]->len -= 1;
    return true;
}

void mapI32Ref_Iterator_Reset(MapI32R_Iterator *it)
{
    if (it == NULL) {
        return;
    }
    
    it->slotNumber        = 0;
    it->indexItemNumber   = 0;
    it->isFirstIteration  = true;
}

void mapI32Ref_Iterator_Destroy(MapI32R_Iterator *it)
{
    free(it);
}
//------------------------------------------------------------------------------

MapI32R *mapI32Ref_Create()
{
    MapI32R *result  = g_Mallocf(sizeof(MapI32R));
    result->len   = 0;
    result->nodes  = NULL;
    
    return result;
}

/*void mapik_Clean(MapIK *map)
{
    if (map == NULL) {
        return;
    }
    
    for (uint32_t i = 0; i < map->size; i++) {
        __nodeDestroy(map->nodes[i]);
    }
    
    free(map->nodes);
    map->size   = 0;
    map->nodes  = NULL;
}*/

void mapI32Ref_Destroy(MapI32R *map)
{
    if (map == NULL) {
        return;
    }
    
    for (uint32_t i = 0; i < map->len; i++) {
        __nodeDestroy(map->nodes[i]);
    }
    
    free(map->nodes);
    free(map);
}

bool mapI32Ref_Set(MapI32R *map, int32_t key, void *value, void (*funDestroyValue)(void*))
{
    if (map == NULL) {
        return false;
    }
    
    if (map->len == 0) {
        //__initMapNodes(map);
        map->nodes = g_Mallocf(MAP_NODES_START_LEN * sizeof(void*));
        map->len   = MAP_NODES_START_LEN;

        for (uint32_t i = 0; i < map->len; i++) {
            map->nodes[i] = NULL;
        }
    }
    
    uint32_t hash = __hashInt32(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        map->nodes[hash] = __nodeCreate();
        __nodeAddIntKey(map->nodes[hash], __nodePairCreate(key, value, funDestroyValue));
    }
    else {
        for (uint32_t i = 0; i < map->nodes[hash]->len; i++) {
            // Обновим данные
            if (map->nodes[hash]->rows[i]->key == key) {
                if (map->nodes[hash]->rows[i]->funDestroyValue != NULL) {
                    map->nodes[hash]->rows[i]->funDestroyValue(map->nodes[hash]->rows[i]->value);
                }
                
                map->nodes[hash]->rows[i]->value            = value;
                map->nodes[hash]->rows[i]->funDestroyValue  = funDestroyValue;
                return true;
            }
        }
        
        // Заполнили полностью
        if ( 
               map->nodes[hash]->len > 0 
            && map->nodes[hash]->len == map->nodes[hash]->size
        ) {
            __expandMap(map);
            hash = __hashInt32(key, map->len);
            
            if (map->nodes[hash] == NULL) {
                map->nodes[hash] = __nodeCreate();
            }
        }
        
        __nodeAddIntKey(map->nodes[hash], __nodePairCreate(key, value, funDestroyValue));
    }
    
    return true;
}

MapI32RNodePair  *mapI32Ref_Get(MapI32R *map, int32_t key)
{
    if (map == NULL || map->len == 0) {
        return NULL;
    }
    
    uint32_t hash = __hashInt32(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return NULL;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->len; i++) {
        if (map->nodes[hash]->rows[i]->key == key) {
            return map->nodes[hash]->rows[i];
        }
    }
    
    return NULL;
}

void *mapI32Ref_GetValue(MapI32R *map, int32_t key)
{
    if (map == NULL || map->len == 0) {
        return NULL;
    }
    
    uint32_t hash = __hashInt32(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return NULL;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->len; i++) {
        if (map->nodes[hash]->rows[i]->key == key) {
            return map->nodes[hash]->rows[i]->value;
        }
    }
    
    return NULL;
}

bool mapI32Ref_Exist(MapI32R *map, int32_t key)
{
    if (map == NULL || map->len == 0) {
        return false;
    }
    
    uint32_t hash = __hashInt32(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return false;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->len; i++) {
        if (map->nodes[hash]->rows[i]->key == key) {
            return true;
        }
    }
    
    return false;
}

bool mapI32Ref_Remove(MapI32R *map, int32_t key)
{
    if (map == NULL || map->len == 0) {
        return false;
    }
    
    uint32_t hash = __hashInt32(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return false;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->len; i++) {
        if (map->nodes[hash]->rows[i]->key == key) {
            __nodePairDestroy(map->nodes[hash]->rows[i]);
            
            memmove(   &(map->nodes[hash]->rows[i])
                     , &(map->nodes[hash]->rows[i + 1])
                     , (map->nodes[hash]->len - (i + 1)) * sizeof(void*));

            map->nodes[hash]->len -= 1;
            return true;
        }
    }
    
    return false;
}

uint32_t mapI32Ref_GetTotalCount(MapI32R *map)
{
    if (map == NULL || map->len == 0) {
        return 0;
    }
    
    uint32_t result = 0;
    
    for (uint32_t i = 0; i < map->len; i++) {
        MapI32RNode *item = map->nodes[i];
        result += item->len;
    }
    
    return result;
}

void mapI32Ref_DebugPrint(MapI32R *map)
{
    if (map == NULL) {
        return;
    }
    
    printf("Map size nodes: %u\n", map->len);
    
    uint32_t i, j;
    
    for (i = 0; i < map->len; i++) {
        if (map->nodes[i] != NULL) {
            printf("[%u]INT   len: %u, size: %u ", i, map->nodes[i]->len, map->nodes[i]->size);
            for (j = 0; j < map->nodes[i]->len; j++) {
                printf("'%d' ", map->nodes[i]->rows[j]->key);
            }
        }
        else {
            printf("[%u] = NULL", i);
        }
        
        printf("\n");
    }
}