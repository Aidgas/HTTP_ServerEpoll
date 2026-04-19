#include "map_u64_ref.h"
 
#define MAP_NODES_START_LEN            1
#define MAP_NODES_ROWS_START_SIZE      10

static uint32_t __hashUInt64(uint64_t key, uint32_t size) {
    uint64_t v = key * 3935559000370003845 + 2691343689449507681;

    v ^= v >> 21;
    v ^= v << 37;
    v ^= v >>  4;

    v *= 4768777513237032717;

    v ^= v << 20;
    v ^= v >> 41;
    v ^= v <<  5;

    return v % size;
}

static MapU64RNodePair *__nodePairCreate(uint64_t key, void *value, void (*funDestroyValue)(void*))
{
    MapU64RNodePair *result  = g_Mallocf(sizeof(MapU64RNodePair));
    result->key                 = key;
    result->value               = value;
    result->funDestroyValue     = funDestroyValue;
    return result;
}

static void __nodePairDestroy(MapU64RNodePair *npair)
{
    if (npair == NULL) {
        return;
    }
    
    if (npair->value != NULL && npair->funDestroyValue != NULL) {
        npair->funDestroyValue(npair->value);
    }
    free(npair);
}

static MapU64RNode *__nodeCreate()
{
    MapU64RNode *result      = g_Mallocf(sizeof(MapU64RNode));
    result->len    = 0;
    result->size   = 0;
    result->rows   = NULL;
    return result;
}

static void __nodeDestroy(MapU64RNode *node)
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

static bool __nodeAddIntKey(MapU64RNode *node, MapU64RNodePair *add)
{
    if (node == NULL) {
        return false;
    }
    
    if (node->size == 0) {
        node->rows = g_Mallocf(MAP_NODES_ROWS_START_SIZE * sizeof(void*));
        node->size = MAP_NODES_ROWS_START_SIZE;
    }
    else {
        if (node->len + 1 > node->size) {
            node->size += 10;
            node->rows = g_Reallocf(node->rows, node->size * sizeof(void*));
        }
    }
    
    node->rows[ node->len++ ] = add;
    return true;
}

static void __expandMap(MapU64R *map)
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
    MapU64RNode **newNodes = g_Mallocf(newSize * sizeof(void*));

    for (i = 0; i < newSize; i++) {
        newNodes[i] = NULL;
    }

    // Копирование старых данных
    for (i = 0; i < map->len; i++) {
        if (map->nodes[i] != NULL) {
            for (j = 0; j < map->nodes[i]->len; j++) {
                // Новый hash для newSize
                hash = __hashUInt64(map->nodes[i]->rows[j]->key, newSize);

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
    map->len  = newSize;
}

/*static void __initMapNodes(MapIK *map) {
    if (map == NULL) {
        return;
    }
    
    map->nodes = g_Mallocf(MAP_NODES_START_SIZE * sizeof(void*));
    map->size  = MAP_NODES_START_SIZE;

    for (uint32_t i = 0; i < map->size; i++) {
        map->nodes[i] = NULL;
    }
}*/

MapU64R *mapU64Ref_Create()
{
    MapU64R *result  = g_Mallocf(sizeof(MapU64R));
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

void mapU64Ref_Destroy(MapU64R *map)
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

bool mapU64Ref_Set(MapU64R *map, uint64_t key, void *value, void (*funDestroyValue)(void*))
{
    if (map == NULL) {
        return false;
    }
    
    if (map->len == 0) {
        //__initMapNodes(map);
        map->nodes = g_Mallocf(MAP_NODES_START_LEN * sizeof(void*));
        map->len  = MAP_NODES_START_LEN;

        for (uint32_t i = 0; i < map->len; i++) {
            map->nodes[i] = NULL;
        }
    }
    
    uint32_t hash = __hashUInt64(key, map->len);
    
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
                /*else {
                    free(map->nodes[hash]->rows[i]->value);
                }*/
                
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
            hash = __hashUInt64(key, map->len);
            
            if (map->nodes[hash] == NULL) {
                map->nodes[hash] = __nodeCreate();
            }
        }
        
        __nodeAddIntKey(map->nodes[hash], __nodePairCreate(key, value, funDestroyValue));
    }
    
    return true;
}

MapU64RNodePair  *mapU64Ref_Get(MapU64R *map, uint64_t key)
{
    if (map == NULL || map->len == 0) {
        return NULL;
    }
    
    uint32_t hash = __hashUInt64(key, map->len);
    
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

void *mapU64Ref_GetValue(MapU64R *map, uint64_t key)
{
    if (map == NULL || map->len == 0) {
        return NULL;
    }
    
    uint32_t hash = __hashUInt64(key, map->len);
    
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

bool mapU64Ref_Exist(MapU64R *map, uint64_t key)
{
    if (map == NULL || map->len == 0) {
        return false;
    }
    
    uint32_t hash = __hashUInt64(key, map->len);
    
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

bool mapU64Ref_Remove(MapU64R *map, uint64_t key)
{
    if (map == NULL || map->len == 0) {
        return false;
    }
    
    uint32_t hash = __hashUInt64(key, map->len);
    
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

void mapU64Ref_DebugPrint(MapU64R *map)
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
                printf("'%lu' ", map->nodes[i]->rows[j]->key);
            }
        }
        else {
            printf("[%u] = NULL", i);
        }
        
        printf("\n");
    }
}