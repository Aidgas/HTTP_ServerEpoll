#include "map_str_ref.h"
 
#define MAP_NODES_START_LEN            1
#define MAP_NODES_ROWS_START_SIZE      10

static uint32_t __hashStrKey(const char *key, uint32_t size)
{
    if (size == 1) {
        return 0;
    }
    
    // djb_hash
    uint32_t hash = 5381;
    while (*key) {
        //hash = ((hash << 5) + hash) + (int) *key++;
        hash = hash * 33 + (int) *key++; 
    }

    return hash % size;
    
    /*uint32_t hash = 0;
    while (*key)
        hash = ((int) *key++) + (hash << 6) + (hash << 16) - hash;

    return hash % size;*/
    
    //typedef uint32_t* P;
    /*uint32_t h = 0x811c9dc5;
    size_t count = strlen(key);
    
    while (count >= 8) {
            h = (h ^ ((((*(uint32_t*)key) << 5) | ((*(uint32_t*)key) >> 27)) ^ *(uint32_t*)(key + 4))) * 0xad3e7;
            count -= 8;
            key += 8;
    }
    #define tmp h = (h ^ *(uint16_t*)key) * 0xad3e7; key += 2;
    if (count & 4) { tmp tmp }
    if (count & 2) { tmp }
    if (count & 1) { h = (h ^ *key) * 0xad3e7; }
    #undef tmp
    return (h ^ (h >> 16)) % size;*/
    
    
    /*size_t count = strlen(key);
    unsigned long int hashval = 101;
    int i = 0;
    
    while( hashval < ULONG_MAX && i < count ) {
        hashval = hashval << 2;
        hashval += key[i] + i * 2;
        i++;
    }

    return hashval % size;*/
    
    /*size_t hash = 0;
    while (*key)
        hash = (hash * 10) + *key++ - '0';
    
    return hash % size;*/
    
    /*size_t hash = 5381;
    while (*key)
        hash = 33 * hash ^ (unsigned char) *key++;
    
    return hash % size;*/
    
    // fnv1a_hash
    /*size_t hash = 0x811c9dc5;
    while (*key) {
        hash ^= (unsigned char) *key++;
        hash *= 0x01000193;
    }
    return hash % size;*/  
    
    /*size_t hash = 0;
    while (*key != '\0') {
        char c = *key++;
        int a = c - '0';
        hash = (hash * 10) + a;     
    } 
    
    return hash % size;*/
    
    // MurmurOAAT32
    /*uint32_t h = 3323198485ul;
    for (;*key;++key) {
        h ^= *key;
        h *= 0x5bd1e995;
        h ^= h >> 15;
    }
    
    return h % size;*/
}

static MapSRNodePair *__nodePairCreate(const char *key, void *value, void (*funDestroyValue)(void*))
{
    MapSRNodePair *result       = g_Mallocf(sizeof(MapSRNodePair));
    result->key                 = ustr_StrNew(key);
    result->value               = value;
    result->funDestroyValue     = funDestroyValue;
    return result;
}

static void __nodePairDestroy(MapSRNodePair *npair)
{
    if (npair == NULL) {
        return;
    }
    
    if (npair->value != NULL && npair->funDestroyValue != NULL) {
        npair->funDestroyValue(npair->value);
    }
    
    free(npair->key);
    free(npair);
}

static MapSRNode *__nodeCreate()
{
    MapSRNode *result   = g_Mallocf(sizeof(MapSRNode));
    result->len         = 0;
    result->size        = 0;
    result->rows        = NULL;
    return result;
}

static void __nodeDestroy(MapSRNode *node)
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

static bool __nodeAddStrKey(MapSRNode *node, MapSRNodePair *add)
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

static void __expandMap(MapSR *map)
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
    MapSRNode **newNodes = g_Mallocf(newSize * sizeof(void*));

    for (i = 0; i < newSize; i++) {
        newNodes[i] = NULL;
    }

    // Копирование старых данных
    for (i = 0; i < map->len; i++) {
        if (map->nodes[i] != NULL) {
            for (j = 0; j < map->nodes[i]->len; j++) {
                // Новый hash для newSize
                hash = __hashStrKey(map->nodes[i]->rows[j]->key, newSize);

                if (newNodes[hash] == NULL) {
                    newNodes[hash] = __nodeCreate();
                }

                __nodeAddStrKey(newNodes[hash], map->nodes[i]->rows[j]);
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

//------------------------------------------------------------------------------
MapSR_Iterator *mapStrRef_Iterator_Create(MapSR *srcObj)
{
    MapSR_Iterator *result    = g_Mallocf(sizeof(MapSR_Iterator));
    result->srcObj            = srcObj;
    result->slotNumber        = 0;
    result->indexItemNumber   = 0;
    result->isFirstIteration  = true;
    
    return result;
}

void *mapStrRef_Iterator_GetNextValue(MapSR_Iterator *it)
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

MapSRNodePair *mapStrRef_Iterator_GetNext(MapSR_Iterator *it)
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
    
    return it->srcObj->nodes[it->slotNumber]->rows[ it->indexItemNumber ];
}

bool mapStrRef_Iterator_Remove(MapSR_Iterator *it)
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

void mapStrRef_Iterator_Reset(MapSR_Iterator *it)
{
    if (it == NULL) {
        return;
    }
    
    it->slotNumber        = 0;
    it->indexItemNumber   = 0;
    it->isFirstIteration  = true;
}

void mapStrRef_Iterator_Destroy(MapSR_Iterator *it)
{
    free(it);
}
//------------------------------------------------------------------------------

MapSR *mapStrRef_Create()
{
    MapSR *result   = g_Mallocf(sizeof(MapSR));
    result->len  = 0;
    result->nodes = NULL;
    
    return result;
}

void mapStrRef_Destroy(MapSR *map)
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

bool mapStrRef_Set(MapSR *map, const char *key, void *value, void (*funDestroyValue)(void*))
{
    if (map == NULL || key == NULL) {
        return false;
    }
    
    if (map->len == 0) {
        //__initMapNodes(map);
        map->nodes = g_Mallocf(MAP_NODES_START_LEN * sizeof(void*));
        map->len = MAP_NODES_START_LEN;

        for (uint32_t i = 0; i < map->len; i++) {
            map->nodes[i] = NULL;
        }
    }
    
    uint32_t hash = __hashStrKey(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        map->nodes[hash] = __nodeCreate();
        __nodeAddStrKey(map->nodes[hash], __nodePairCreate(key, value, funDestroyValue));
    }
    else {
        for (uint32_t i = 0; i < map->nodes[hash]->len; i++) {
            // Обновим данные
            if (strcmp(map->nodes[hash]->rows[i]->key, key) == 0) {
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
            hash = __hashStrKey(key, map->len);
            
            if (map->nodes[hash] == NULL) {
                map->nodes[hash] = __nodeCreate();
            }
        }
        
        __nodeAddStrKey(map->nodes[hash], __nodePairCreate(key, value, funDestroyValue));
    }
    
    return true;
}

MapSRNodePair *mapStrRef_Get(MapSR *map, const char *key)
{
    if (map == NULL || key == NULL || map->len == 0) {
        return NULL;
    }
    
    uint32_t hash = __hashStrKey(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return NULL;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->len; i++) {
        if (strcmp(map->nodes[hash]->rows[i]->key, key) == 0) {
            return map->nodes[hash]->rows[i];
        }
    }
    
    return NULL;
}

void *mapStrRef_GetValue(MapSR *map, const char *key)
{
    if (map == NULL || key == NULL || map->len == 0) {
        return NULL;
    }
    
    uint32_t hash = __hashStrKey(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return NULL;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->len; i++) {
        if (strcmp(map->nodes[hash]->rows[i]->key, key) == 0) {
            return map->nodes[hash]->rows[i]->value;
        }
    }
    
    return NULL;
}

bool mapStrRef_Exist(MapSR *map, const char *key)
{
    if (map == NULL || key == NULL || map->len == 0) {
        return false;
    }
    
    uint32_t hash = __hashStrKey(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return false;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->len; i++) {
        if (strcmp(map->nodes[hash]->rows[i]->key, key) == 0) {
            return true;
        }
    }
    
    return false;
}

bool mapStrRef_Remove(MapSR *map, const char *key)
{
    if (map == NULL || key == NULL || map->len == 0) {
        return false;
    }
    
    uint32_t hash = __hashStrKey(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return false;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->len; i++) {
        if (strcmp(map->nodes[hash]->rows[i]->key, key) == 0) {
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

uint32_t mapStrRef_GetTotalCount(MapSR *map)
{
    if (map == NULL || map->len == 0) {
        return 0;
    }
    
    uint32_t result = 0;
    
    for (uint32_t i = 0; i < map->len; i++) {
        MapSRNode *item = map->nodes[i];
        result += item->len;
    }
    
    return result;
}

void mapStrRef_DebugPrint(MapSR *map)
{
    if (map == NULL) {
        return;
    }
    
    printf("Map size nodes: %u\n", map->len);
    
    uint32_t i, j;
    
    for (i = 0; i < map->len; i++) {
        if (map->nodes[i] != NULL) {
            printf("[%u]STR   len: %u, size: %u ", i, map->nodes[i]->len, map->nodes[i]->size);
            for (j = 0; j < map->nodes[i]->len; j++) {
                printf("'%s' ", (char *) map->nodes[i]->rows[j]->key);
            }
        }
        else {
            printf("[%u] = NULL", i);
        }
        
        printf("\n");
    }
}

void mapStrRef_Clear(MapSR *map)
{
    if (map == NULL) {
        return;
    }
    
    for (uint32_t i = 0; i < map->len; i++) {
        __nodeDestroy(map->nodes[i]);
    }
    
    free(map->nodes);
    
    map->len  = 0;
    map->nodes = NULL;
}