#include "map_u32_u32.h"
 
#define MAP_NODES_START_LEN            1
#define MAP_NODES_ROWS_START_SIZE      10

// Robert Jenkins' 32 bit integer hash function
static uint32_t __hashUint32(uint32_t a, uint32_t size)
{
   a = (a+0x7ed55d16) + (a<<12);
   a = (a^0xc761c23c) ^ (a>>19);
   a = (a+0x165667b1) + (a<<5);
   a = (a+0xd3a2646c) ^ (a<<9);
   a = (a+0xfd7046c5) + (a<<3);
   a = (a^0xb55a4f09) ^ (a>>16);
   return a % size;
}

static MapU32U32NodePair *__nodePairCreate(uint32_t key, uint32_t value)
{
    MapU32U32NodePair *result  = g_Mallocf(sizeof(MapU32U32NodePair));
    result->key                 = key;
    result->value               = value;
    return result;
}

static void __nodePairDestroy(MapU32U32NodePair *npair)
{
    if (npair == NULL) {
        return;
    }
    
    free(npair);
}

static MapU32U32Node *__nodeCreate()
{
    MapU32U32Node *result    = g_Mallocf(sizeof(MapU32U32Node));
    result->len    = 0;
    result->size   = 0;
    result->rows   = NULL;
    return result;
}

static void __nodeDestroy(MapU32U32Node *node)
{
    if (node == NULL) {
        return;
    }
    
    uint32_t i;
    
    for (i = 0; i < node->len; i++) {
        __nodePairDestroy(node->rows[i]);
    }
    
    free(node->rows);
    free(node);
}

static bool __nodeAddIntKey(MapU32U32Node *node, MapU32U32NodePair *add)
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

static void __expandMap(MapU32U32 *map)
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
    MapU32U32Node **newNodes = g_Mallocf(newSize * sizeof(void*));

    for (i = 0; i < newSize; i++) {
        newNodes[i] = NULL;
    }

    // Копирование старых данных
    for (i = 0; i < map->len; i++) {
        if (map->nodes[i] != NULL) {
            for (j = 0; j < map->nodes[i]->len; j++) {
                // Новый hash для newSize
                hash = __hashUint32(map->nodes[i]->rows[j]->key, newSize);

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

/*static void __initMapNodes(MapU32 *map) {
    if (map == NULL) {
        return;
    }
    
    map->nodes = g_Mallocf(MAP_NODES_START_SIZE * sizeof(void*));
    map->size  = MAP_NODES_START_SIZE;

    for (uint32_t i = 0; i < map->size; i++) {
        map->nodes[i] = NULL;
    }
}*/

MapU32U32 *mapU32U32_Create()
{
    MapU32U32 *result  = g_Mallocf(sizeof(MapU32U32));
    result->len   = 0;
    result->nodes  = NULL;
    
    return result;
}

void mapU32U32_Destroy(MapU32U32 *map)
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

bool mapU32U32_Set(MapU32U32 *map, uint32_t key, uint32_t value)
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
    
    uint32_t hash = __hashUint32(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        map->nodes[hash] = __nodeCreate();
        __nodeAddIntKey(map->nodes[hash], __nodePairCreate(key, value));
    }
    else {
        for (uint32_t i = 0; i < map->nodes[hash]->len; i++) {
            // Обновим данные
            if (map->nodes[hash]->rows[i]->key == key) {
                map->nodes[hash]->rows[i]->value = value;
                return true;
            }
        }
        
        // Заполнили полностью
        if ( 
               map->nodes[hash]->len > 0 
            && map->nodes[hash]->len == map->nodes[hash]->size
        ) {
            __expandMap(map);
            hash = __hashUint32(key, map->len);
            
            if (map->nodes[hash] == NULL) {
                map->nodes[hash] = __nodeCreate();
            }
        }
        
        __nodeAddIntKey(map->nodes[hash], __nodePairCreate(key, value));
    }
    
    return true;
}

MapU32U32NodePair  *mapU32U32_Get(MapU32U32 *map, uint32_t key)
{
    if (map == NULL || map->len == 0) {
        return NULL;
    }
    
    uint32_t hash = __hashUint32(key, map->len);
    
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

bool mapU32U32_GetValue(MapU32U32 *map, uint32_t key, uint32_t *value)
{
    if (map == NULL || map->len == 0) {
        return false;
    }
    
    uint32_t hash = __hashUint32(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return false;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->len; i++) {
        if (map->nodes[hash]->rows[i]->key == key) {
            *value = map->nodes[hash]->rows[i]->value;
            return true;
        }
    }
    
    return false;
}

bool mapU32U32_Exist(MapU32U32 *map, uint32_t key)
{
    if (map == NULL || map->len == 0) {
        return false;
    }
    
    uint32_t hash = __hashUint32(key, map->len);
    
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

bool mapU32U32_Remove(MapU32U32 *map, uint32_t key)
{
    if (map == NULL || map->len == 0) {
        return false;
    }
    
    uint32_t hash = __hashUint32(key, map->len);
    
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

void mapU32U32_DebugPrint(MapU32U32 *map)
{
    if (map == NULL) {
        return;
    }
    
    printf("Map size nodes: %u\n", map->len);
    
    uint32_t i, j;
    
    for (i = 0; i < map->len; i++) {
        if (map->nodes[i] != NULL) {
            printf("[%u]U32   len: %u, size: %u ", i, map->nodes[i]->len, map->nodes[i]->size);
            for (j = 0; j < map->nodes[i]->len; j++) {
                printf("'%u' -> %u, ", map->nodes[i]->rows[j]->key, map->nodes[i]->rows[j]->value);
            }
        }
        else {
            printf("[%u] = NULL", i);
        }
        
        printf("\n");
    }
}