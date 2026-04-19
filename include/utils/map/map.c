#include "map.h"
 
#define MAP_NODES_START_LEN            1
#define MAP_NODES_ROWS_START_SIZE      10

static inline uint64_t ror64(uint64_t v, int r) {
    return (v >> r) | (v << (64 - r));
}

static uint64_t __hashInt64(int64_t key, uint32_t size) {
    if (size == 1) {
        return 0;
    }
    
    uint64_t x = key < 0 ? -key : key;
    
    /*x = (x ^ (x >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    x = (x ^ (x >> 27)) * UINT64_C(0x94d049bb133111eb);
    x = x ^ (x >> 31);
    return x % size;*/
    
    x ^= ror64(x, 25) ^ ror64(x, 50);
    x *= 0xA24BAED4963EE407UL;
    x ^= ror64(x, 24) ^ ror64(x, 49);
    x *= 0x9FB21C651E98DF25UL;
    return (x ^ x >> 28) % size;
}

static uint64_t __hashReal(double key, uint32_t size) {
    if (size == 1) {
        return 0;
    }
    
    uint64_t x = key < 0 ? (uint64_t)(-key) : (uint64_t) key;
    
    /*x = (x ^ (x >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    x = (x ^ (x >> 27)) * UINT64_C(0x94d049bb133111eb);
    x = x ^ (x >> 31);
    return x % size;*/
    
    x ^= ror64(x, 25) ^ ror64(x, 50);
    x *= 0xA24BAED4963EE407UL;
    x ^= ror64(x, 24) ^ ror64(x, 49);
    x *= 0x9FB21C651E98DF25UL;
    return (x ^ x >> 28) % size;
}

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

static MapNodePair_StrKey *__nodePairCreate_StrKey(const char *key, void *value, void (*funDestroyValue)(void*))
{
    MapNodePair_StrKey *result  = g_Mallocf(sizeof(MapNodePair_StrKey));
    result->key                 = ustr_StrNew(key);
    result->value               = value;
    result->funDestroyValue     = funDestroyValue;
    return result;
}

static MapNodePair_IntKey *__nodePairCreate_IntKey(int64_t key, void *value, void (*funDestroyValue)(void*))
{
    MapNodePair_IntKey *result  = g_Mallocf(sizeof(MapNodePair_IntKey));
    result->key                 = key;
    result->value               = value;
    result->funDestroyValue     = funDestroyValue;
    return result;
}

static MapNodePair_RealKey *__nodePairCreate_RealKey(double key, void *value, void (*funDestroyValue)(void*))
{
    MapNodePair_RealKey *result  = g_Mallocf(sizeof(MapNodePair_RealKey));
    result->key                  = key;
    result->value                = value;
    result->funDestroyValue      = funDestroyValue;
    return result;
}

static void __nodePairDestroyStrKey(MapNodePair_StrKey *npair)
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

static void __nodePairDestroyIntKey(MapNodePair_IntKey *npair)
{
    if (npair == NULL) {
        return;
    }
    
    if (npair->value != NULL && npair->funDestroyValue != NULL) {
        npair->funDestroyValue(npair->value);
    }
    free(npair);
}

static void __nodePairDestroyRealKey(MapNodePair_RealKey *npair)
{
    if (npair == NULL) {
        return;
    }
    
    if (npair->value != NULL && npair->funDestroyValue != NULL) {
        npair->funDestroyValue(npair->value);
    }
    free(npair);
}

static MapNode *__nodeCreate()
{
    MapNode *result      = g_Mallocf(sizeof(MapNode));
    result->lenStrKey    = 0;
    result->sizeStrKey   = 0;
    
    result->lenIntKey    = 0;
    result->sizeIntKey   = 0;
    
    result->lenRealKey   = 0;
    result->sizeRealKey  = 0;
    
    result->rowsStrKey   = NULL;
    result->rowsIntKey   = NULL;
    result->rowsRealKey  = NULL;
    return result;
}

static void __nodeDestroy(MapNode *node)
{
    if (node == NULL) {
        return;
    }
    
    uint32_t i;
    
    for (i = 0; i < node->lenStrKey; i++) {
        __nodePairDestroyStrKey(node->rowsStrKey[i]);
    }
    
    for (i = 0; i < node->lenIntKey; i++) {
        __nodePairDestroyIntKey(node->rowsIntKey[i]);
    }
    
    for (i = 0; i < node->lenRealKey; i++) {
        __nodePairDestroyRealKey(node->rowsRealKey[i]);
    }
    
    free(node->rowsStrKey);
    free(node->rowsIntKey);
    free(node->rowsRealKey);
    free(node);
}

static bool __nodeAddStrKey(MapNode *node, MapNodePair_StrKey *add)
{
    if (node == NULL) {
        return false;
    }
    
    if (node->sizeStrKey == 0) {
        node->rowsStrKey = g_Mallocf(MAP_NODES_ROWS_START_SIZE * sizeof(void*));
        node->sizeStrKey = MAP_NODES_ROWS_START_SIZE;
    }
    else {
        if (node->lenStrKey + 1 > node->sizeStrKey) {
            node->sizeStrKey += 10;
            node->rowsStrKey = g_Reallocf(node->rowsStrKey, node->sizeStrKey * sizeof(void*));
        }
    }
    
    node->rowsStrKey[ node->lenStrKey++ ] = add;
    return true;
}

static bool __nodeAddIntKey(MapNode *node, MapNodePair_IntKey *add)
{
    if (node == NULL) {
        return false;
    }
    
    if (node->sizeIntKey == 0) {
        node->rowsIntKey = g_Mallocf(MAP_NODES_ROWS_START_SIZE * sizeof(void*));
        node->sizeIntKey = MAP_NODES_ROWS_START_SIZE;
    }
    else {
        if (node->lenIntKey + 1 > node->sizeIntKey) {
            node->sizeIntKey += 10;
            node->rowsIntKey = g_Reallocf(node->rowsIntKey, node->sizeIntKey * sizeof(void*));
        }
    }
    
    node->rowsIntKey[ node->lenIntKey++ ] = add;
    return true;
}

static bool __nodeAddRealKey(MapNode *node, MapNodePair_RealKey *add)
{
    if (node == NULL) {
        return false;
    }
    
    if (node->sizeRealKey == 0) {
        node->rowsRealKey = g_Mallocf(MAP_NODES_ROWS_START_SIZE * sizeof(void*));
        node->sizeRealKey = MAP_NODES_ROWS_START_SIZE;
    }
    else {
        if (node->lenRealKey + 1 > node->sizeRealKey) {
            node->sizeRealKey += 10;
            node->rowsRealKey = g_Reallocf(node->rowsRealKey, node->sizeRealKey * sizeof(void*));
        }
    }
    
    node->rowsRealKey[ node->lenRealKey++ ] = add;
    return true;
}

static void __expandMap(Map *map)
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
    MapNode **newNodes = g_Mallocf(newSize * sizeof(void*));

    for (i = 0; i < newSize; i++) {
        newNodes[i] = NULL;
    }

    // Копирование старых данных
    for (i = 0; i < map->len; i++) {
        if (map->nodes[i] != NULL) {
            for (j = 0; j < map->nodes[i]->lenStrKey; j++) {
                // Новый hash для newSize
                hash = __hashStrKey(map->nodes[i]->rowsStrKey[j]->key, newSize);

                if (newNodes[hash] == NULL) {
                    newNodes[hash] = __nodeCreate();
                }

                __nodeAddStrKey(newNodes[hash], map->nodes[i]->rowsStrKey[j]);
            }
            
            for (j = 0; j < map->nodes[i]->lenIntKey; j++) {
                // Новый hash для newSize
                hash = __hashInt64(map->nodes[i]->rowsIntKey[j]->key, newSize);

                if (newNodes[hash] == NULL) {
                    newNodes[hash] = __nodeCreate();
                }

                __nodeAddIntKey(newNodes[hash], map->nodes[i]->rowsIntKey[j]);
            }
            
            for (j = 0; j < map->nodes[i]->lenRealKey; j++) {
                // Новый hash для newSize
                hash = __hashReal(map->nodes[i]->rowsRealKey[j]->key, newSize);

                if (newNodes[hash] == NULL) {
                    newNodes[hash] = __nodeCreate();
                }

                __nodeAddRealKey(newNodes[hash], map->nodes[i]->rowsRealKey[j]);
            }
            
            if (map->nodes[i]->rowsStrKey != NULL) {
                free(map->nodes[i]->rowsStrKey);
            }
            
            if (map->nodes[i]->rowsIntKey != NULL) {
                free(map->nodes[i]->rowsIntKey);
            }
            
            if (map->nodes[i]->rowsRealKey != NULL) {
                free(map->nodes[i]->rowsRealKey);
            }
            
            free(map->nodes[i]);
        }
    }

    free(map->nodes);
    map->nodes = newNodes;
    map->len  = newSize;
}

static void __initMapNodes(Map *map) {
    if (map == NULL) {
        return;
    }
    
    map->nodes = g_Mallocf(MAP_NODES_START_LEN * sizeof(void*));
    map->len = MAP_NODES_START_LEN;

    for (uint32_t i = 0; i < map->len; i++) {
        map->nodes[i] = NULL;
    }
}

//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
Map_StrIterator *map_StrIterator_Create(Map *srcObj)
{
    Map_StrIterator *result    = g_Mallocf(sizeof(Map_StrIterator));
    result->srcObj             = srcObj;
    result->slotNumber         = 0;
    result->indexItemNumber    = 0;
    result->isFirstIteration   = true;
    
    return result;
}

void *map_StrIterator_GetNextValue(Map_StrIterator *it)
{
    if (   it == NULL
        || it->srcObj == NULL
        || it->srcObj->len == 0
        || it->slotNumber > it->srcObj->len - 1
        || it->srcObj->nodes[it->slotNumber]->lenStrKey == 0
    ) {
        return NULL;
    }
    
    if (it->isFirstIteration) {
        it->isFirstIteration = false;
    }
    else {
        it->indexItemNumber++;
    }
        
    if (it->indexItemNumber > it->srcObj->nodes[it->slotNumber]->lenStrKey - 1) {
        it->indexItemNumber = 0;
        it->slotNumber++;
    }

    if (it->slotNumber > it->srcObj->len - 1) {
        return NULL;
    }
    
    if (it->srcObj->nodes[it->slotNumber]->lenStrKey == 0) {
        return NULL;
    }
    
    return it->srcObj->nodes[it->slotNumber]->rowsStrKey[ it->indexItemNumber ]->value;
}

MapNodePair_StrKey *map_StrIterator_GetNext(Map_StrIterator *it)
{
    if (   it == NULL
        || it->srcObj == NULL
        || it->srcObj->len == 0
        || it->slotNumber > it->srcObj->len - 1
        || it->srcObj->nodes[it->slotNumber]->lenStrKey == 0
    ) {
        return NULL;
    }
    
    if (it->isFirstIteration) {
        it->isFirstIteration = false;
    }
    else {
        it->indexItemNumber++;
    }
        
    if (it->indexItemNumber > it->srcObj->nodes[it->slotNumber]->lenStrKey - 1) {
        it->indexItemNumber = 0;
        it->slotNumber++;
    }

    if (it->slotNumber > it->srcObj->len - 1) {
        return NULL;
    }
    
    if (it->srcObj->nodes[it->slotNumber]->lenStrKey == 0) {
        return NULL;
    }
    
    return it->srcObj->nodes[it->slotNumber]->rowsStrKey[ it->indexItemNumber ];
}

bool map_StrIterator_Remove(Map_StrIterator *it)
{
    if (   it == NULL
        || it->srcObj == NULL
        || it->srcObj->len == 0
        || it->slotNumber > it->srcObj->len - 1
        || it->srcObj->nodes[it->slotNumber]->lenStrKey == 0
        || it->indexItemNumber > it->srcObj->nodes[it->slotNumber]->lenStrKey - 1
    ) {
        return false;
    }
    
    __nodePairDestroyStrKey(it->srcObj->nodes[it->slotNumber]->rowsStrKey[it->indexItemNumber]);

    memmove(   &(it->srcObj->nodes[it->slotNumber]->rowsStrKey[it->indexItemNumber])
             , &(it->srcObj->nodes[it->slotNumber]->rowsStrKey[it->indexItemNumber + 1])
             , (it->srcObj->nodes[it->slotNumber]->lenStrKey - (it->indexItemNumber + 1)) * sizeof(void*));

    it->srcObj->nodes[it->slotNumber]->lenStrKey -= 1;
    return true;
}

void map_StrIterator_Reset(Map_StrIterator *it)
{
    if (it == NULL) {
        return;
    }
    
    it->slotNumber        = 0;
    it->indexItemNumber   = 0;
    it->isFirstIteration  = true;
}

void map_StrIterator_Destroy(Map_StrIterator *it)
{
    free(it);
}
//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
Map_IntIterator *map_IntIterator_Create(Map *srcObj)
{
    Map_IntIterator *result    = g_Mallocf(sizeof(Map_IntIterator));
    result->srcObj             = srcObj;
    result->slotNumber         = 0;
    result->indexItemNumber    = 0;
    result->isFirstIteration   = true;
    
    return result;
}

void *map_IntIterator_GetNextValue(Map_IntIterator *it)
{
    if (   it == NULL
        || it->srcObj == NULL
        || it->srcObj->len == 0
        || it->slotNumber > it->srcObj->len - 1
        || it->srcObj->nodes[it->slotNumber]->lenIntKey == 0
    ) {
        return NULL;
    }
    
    if (it->isFirstIteration) {
        it->isFirstIteration = false;
    }
    else {
        it->indexItemNumber++;
    }
        
    if (it->indexItemNumber > it->srcObj->nodes[it->slotNumber]->lenIntKey - 1) {
        it->indexItemNumber = 0;
        it->slotNumber++;
    }

    if (it->slotNumber > it->srcObj->len - 1) {
        return NULL;
    }
    
    if (it->srcObj->nodes[it->slotNumber]->lenIntKey == 0) {
        return NULL;
    }
    
    return it->srcObj->nodes[it->slotNumber]->rowsIntKey[ it->indexItemNumber ]->value;
}

MapNodePair_IntKey *map_IntIterator_GetNext(Map_IntIterator *it)
{
    if (   it == NULL
        || it->srcObj == NULL
        || it->srcObj->len == 0
        || it->slotNumber > it->srcObj->len - 1
        || it->srcObj->nodes[it->slotNumber]->lenIntKey == 0
    ) {
        return NULL;
    }
    
    if (it->isFirstIteration) {
        it->isFirstIteration = false;
    }
    else {
        it->indexItemNumber++;
    }
        
    if (it->indexItemNumber > it->srcObj->nodes[it->slotNumber]->lenIntKey - 1) {
        it->indexItemNumber = 0;
        it->slotNumber++;
    }

    if (it->slotNumber > it->srcObj->len - 1) {
        return NULL;
    }
    
    if (it->srcObj->nodes[it->slotNumber]->lenIntKey == 0) {
        return NULL;
    }
    
    return it->srcObj->nodes[it->slotNumber]->rowsIntKey[ it->indexItemNumber ];
}

bool map_IntIterator_Remove(Map_IntIterator *it)
{
    if (   it == NULL
        || it->srcObj == NULL
        || it->srcObj->len == 0
        || it->slotNumber > it->srcObj->len - 1
        || it->srcObj->nodes[it->slotNumber]->lenIntKey == 0
        || it->indexItemNumber > it->srcObj->nodes[it->slotNumber]->lenIntKey - 1
    ) {
        return false;
    }
    
    __nodePairDestroyIntKey(it->srcObj->nodes[it->slotNumber]->rowsIntKey[it->indexItemNumber]);

    memmove(   &(it->srcObj->nodes[it->slotNumber]->rowsIntKey[it->indexItemNumber])
             , &(it->srcObj->nodes[it->slotNumber]->rowsIntKey[it->indexItemNumber + 1])
             , (it->srcObj->nodes[it->slotNumber]->lenIntKey - (it->indexItemNumber + 1)) * sizeof(void*));

    it->srcObj->nodes[it->slotNumber]->lenIntKey -= 1;
    return true;
}

void map_IntIterator_Reset(Map_IntIterator *it)
{
    if (it == NULL) {
        return;
    }
    
    it->slotNumber        = 0;
    it->indexItemNumber   = 0;
    it->isFirstIteration  = true;
}

void map_IntIterator_Destroy(Map_IntIterator *it)
{
    free(it);
}
//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
Map_RealIterator *map_RealIterator_Create(Map *srcObj)
{
    Map_RealIterator *result    = g_Mallocf(sizeof(Map_RealIterator));
    result->srcObj              = srcObj;
    result->slotNumber          = 0;
    result->indexItemNumber     = 0;
    result->isFirstIteration    = true;
    
    return result;
}

void *map_RealIterator_GetNextValue(Map_RealIterator *it)
{
    if (   it == NULL
        || it->srcObj == NULL
        || it->srcObj->len == 0
        || it->slotNumber > it->srcObj->len - 1
        || it->srcObj->nodes[it->slotNumber]->lenRealKey == 0
    ) {
        return NULL;
    }
    
    if (it->isFirstIteration) {
        it->isFirstIteration = false;
    }
    else {
        it->indexItemNumber++;
    }
        
    if (it->indexItemNumber > it->srcObj->nodes[it->slotNumber]->lenRealKey - 1) {
        it->indexItemNumber = 0;
        it->slotNumber++;
    }

    if (it->slotNumber > it->srcObj->len - 1) {
        return NULL;
    }
    
    if (it->srcObj->nodes[it->slotNumber]->lenRealKey == 0) {
        return NULL;
    }
    
    return it->srcObj->nodes[it->slotNumber]->rowsRealKey[ it->indexItemNumber ]->value;
}

MapNodePair_RealKey *map_RealIterator_GetNext(Map_RealIterator *it)
{
    if (   it == NULL
        || it->srcObj == NULL
        || it->srcObj->len == 0
        || it->slotNumber > it->srcObj->len - 1
        || it->srcObj->nodes[it->slotNumber]->lenRealKey == 0
    ) {
        return NULL;
    }
    
    if (it->isFirstIteration) {
        it->isFirstIteration = false;
    }
    else {
        it->indexItemNumber++;
    }
        
    if (it->indexItemNumber > it->srcObj->nodes[it->slotNumber]->lenRealKey - 1) {
        it->indexItemNumber = 0;
        it->slotNumber++;
    }

    if (it->slotNumber > it->srcObj->len - 1) {
        return NULL;
    }
    
    if (it->srcObj->nodes[it->slotNumber]->lenRealKey == 0) {
        return NULL;
    }
    
    return it->srcObj->nodes[it->slotNumber]->rowsRealKey[ it->indexItemNumber ];
}

bool map_RealIterator_Remove(Map_RealIterator *it)
{
    if (   it == NULL
        || it->srcObj == NULL
        || it->srcObj->len == 0
        || it->slotNumber > it->srcObj->len - 1
        || it->srcObj->nodes[it->slotNumber]->lenRealKey == 0
        || it->indexItemNumber > it->srcObj->nodes[it->slotNumber]->lenRealKey - 1
    ) {
        return false;
    }
    
    __nodePairDestroyRealKey(it->srcObj->nodes[it->slotNumber]->rowsRealKey[it->indexItemNumber]);

    memmove(   &(it->srcObj->nodes[it->slotNumber]->rowsRealKey[it->indexItemNumber])
             , &(it->srcObj->nodes[it->slotNumber]->rowsRealKey[it->indexItemNumber + 1])
             , (it->srcObj->nodes[it->slotNumber]->lenRealKey - (it->indexItemNumber + 1)) * sizeof(void*));

    it->srcObj->nodes[it->slotNumber]->lenRealKey -= 1;
    return true;
}

void map_RealIterator_Reset(Map_RealIterator *it)
{
    if (it == NULL) {
        return;
    }
    
    it->slotNumber        = 0;
    it->indexItemNumber   = 0;
    it->isFirstIteration  = true;
}

void map_RealIterator_Destroy(Map_RealIterator *it)
{
    free(it);
}
//------------------------------------------------------------------------------
//------------------------------------------------------------------------------

Map *map_Create()
{
    Map *result   = g_Mallocf(sizeof(Map));
    result->len  = 0;
    result->nodes = NULL;
    
    return result;
}

void map_Destroy(Map *map)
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

bool map_Set_StrKey(Map *map, const char *key, void *value, void (*funDestroyValue)(void*))
{
    if (map == NULL || key == NULL) {
        return false;
    }
    
    if (map->len == 0) {
        __initMapNodes(map);
    }
    
    uint32_t hash = __hashStrKey(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        map->nodes[hash] = __nodeCreate();
        __nodeAddStrKey(map->nodes[hash], __nodePairCreate_StrKey(key, value, funDestroyValue));
    }
    else {
        for (uint32_t i = 0; i < map->nodes[hash]->lenStrKey; i++) {
            // Обновим данные
            if (strcmp(map->nodes[hash]->rowsStrKey[i]->key, key) == 0) {
                if (map->nodes[hash]->rowsStrKey[i]->funDestroyValue != NULL) {
                    map->nodes[hash]->rowsStrKey[i]->funDestroyValue(map->nodes[hash]->rowsStrKey[i]->value);
                }
                /*else {
                    free(map->nodes[hash]->rowsStrKey[i]->value);
                }*/
                
                map->nodes[hash]->rowsStrKey[i]->value            = value;
                map->nodes[hash]->rowsStrKey[i]->funDestroyValue  = funDestroyValue;
                return true;
            }
        }
        
        // Заполнили полностью
        if ( 
               map->nodes[hash]->lenStrKey > 0 
            && map->nodes[hash]->lenStrKey == map->nodes[hash]->sizeStrKey
        ) {
            __expandMap(map);
            hash = __hashStrKey(key, map->len);
            
            if (map->nodes[hash] == NULL) {
                map->nodes[hash] = __nodeCreate();
            }
        }
        
        __nodeAddStrKey(map->nodes[hash], __nodePairCreate_StrKey(key, value, funDestroyValue));
    }
    
    return true;
}

bool map_Set_IntKey(Map *map, const int64_t key, void *value, void (*funDestroyValue)(void*))
{
    if (map == NULL) {
        return false;
    }
    
    if (map->len == 0) {
        __initMapNodes(map);
    }
    
    uint32_t hash = __hashInt64(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        map->nodes[hash] = __nodeCreate();
        __nodeAddIntKey(map->nodes[hash], __nodePairCreate_IntKey(key, value, funDestroyValue));
    }
    else {
        for (uint32_t i = 0; i < map->nodes[hash]->lenIntKey; i++) {
            // Обновим данные
            if (map->nodes[hash]->rowsIntKey[i]->key == key) {
                if (map->nodes[hash]->rowsIntKey[i]->funDestroyValue != NULL) {
                    map->nodes[hash]->rowsIntKey[i]->funDestroyValue(map->nodes[hash]->rowsIntKey[i]->value);
                }
                /*else {
                    free(map->nodes[hash]->rowsIntKey[i]->value);
                }*/
                
                map->nodes[hash]->rowsIntKey[i]->value            = value;
                map->nodes[hash]->rowsIntKey[i]->funDestroyValue  = funDestroyValue;
                return true;
            }
        }
        
        // Заполнили полностью
        if ( 
               map->nodes[hash]->lenIntKey > 0 
            && map->nodes[hash]->lenIntKey == map->nodes[hash]->sizeIntKey
        ) {
            __expandMap(map);
            hash = __hashInt64(key, map->len);
            
            if (map->nodes[hash] == NULL) {
                map->nodes[hash] = __nodeCreate();
            }
        }
        
        __nodeAddIntKey(map->nodes[hash], __nodePairCreate_IntKey(key, value, funDestroyValue));
    }
    
    return true;
}

bool map_Set_RealKey(Map *map, const double key, void *value, void (*funDestroyValue)(void*))
{
    if (map == NULL) {
        return false;
    }
    
    if (map->len == 0) {
        __initMapNodes(map);
    }
    
    uint32_t hash = __hashReal(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        map->nodes[hash] = __nodeCreate();
        __nodeAddRealKey(map->nodes[hash], __nodePairCreate_RealKey(key, value, funDestroyValue));
    }
    else {
        for (uint32_t i = 0; i < map->nodes[hash]->lenRealKey; i++) {
            // Обновим данные
            if (u_IsDoubleEq(map->nodes[hash]->rowsRealKey[i]->key, key)) {
                if (map->nodes[hash]->rowsRealKey[i]->funDestroyValue != NULL) {
                    map->nodes[hash]->rowsRealKey[i]->funDestroyValue(map->nodes[hash]->rowsRealKey[i]->value);
                }
                /*else {
                    free(map->nodes[hash]->rowsRealKey[i]->value);
                }*/
                
                map->nodes[hash]->rowsRealKey[i]->value            = value;
                map->nodes[hash]->rowsRealKey[i]->funDestroyValue  = funDestroyValue;
                return true;
            }
        }
        
        // Заполнили полностью
        if ( 
               map->nodes[hash]->lenRealKey > 0 
            && map->nodes[hash]->lenRealKey == map->nodes[hash]->sizeRealKey
        ) {
            __expandMap(map);
            hash = __hashReal(key, map->len);
            
            if (map->nodes[hash] == NULL) {
                map->nodes[hash] = __nodeCreate();
            }
        }
        
        __nodeAddRealKey(map->nodes[hash], __nodePairCreate_RealKey(key, value, funDestroyValue));
    }
    
    return true;
}

MapNodePair_StrKey *map_Get_StrKey(Map *map, const char *key)
{
    if (map == NULL || key == NULL || map->len == 0) {
        return NULL;
    }
    
    uint32_t hash = __hashStrKey(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return NULL;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->lenStrKey; i++) {
        if (strcmp(map->nodes[hash]->rowsStrKey[i]->key, key) == 0) {
            return map->nodes[hash]->rowsStrKey[i];
        }
    }
    
    return NULL;
}

MapNodePair_IntKey  *map_Get_IntKey(Map *map, int64_t key)
{
    if (map == NULL || map->len == 0) {
        return NULL;
    }
    
    uint32_t hash = __hashInt64(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return NULL;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->lenIntKey; i++) {
        if (map->nodes[hash]->rowsIntKey[i]->key == key) {
            return map->nodes[hash]->rowsIntKey[i];
        }
    }
    
    return NULL;
}

MapNodePair_RealKey *map_Get_RealKey(Map *map, double key)
{
    if (map == NULL || map->len == 0) {
        return NULL;
    }
    
    uint32_t hash = __hashReal(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return NULL;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->lenRealKey; i++) {
        if (u_IsDoubleEq(map->nodes[hash]->rowsRealKey[i]->key, key)) {
            return map->nodes[hash]->rowsRealKey[i];
        }
    }
    
    return NULL;
}

void *map_GetValue_StrKey(Map *map, const char *key)
{
    if (map == NULL || key == NULL || map->len == 0) {
        return NULL;
    }
    
    uint32_t hash = __hashStrKey(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return NULL;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->lenStrKey; i++) {
        if (strcmp(map->nodes[hash]->rowsStrKey[i]->key, key) == 0) {
            return map->nodes[hash]->rowsStrKey[i]->value;
        }
    }
    
    return NULL;
}

void *map_GetValue_IntKey(Map *map, int64_t key)
{
    if (map == NULL || map->len == 0) {
        return NULL;
    }
    
    uint32_t hash = __hashInt64(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return NULL;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->lenIntKey; i++) {
        if (map->nodes[hash]->rowsIntKey[i]->key == key) {
            return map->nodes[hash]->rowsIntKey[i]->value;
        }
    }
    
    return NULL;
}

void *map_GetValue_RealKey(Map *map, double key)
{
    if (map == NULL || map->len == 0) {
        return NULL;
    }
    
    uint32_t hash = __hashReal(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return NULL;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->lenRealKey; i++) {
        if (u_IsDoubleEq(map->nodes[hash]->rowsRealKey[i]->key, key)) {
            return map->nodes[hash]->rowsRealKey[i]->value;
        }
    }
    
    return NULL;
}

bool map_Exist_StrKey(Map *map, const char *key)
{
    if (map == NULL || key == NULL || map->len == 0) {
        return false;
    }
    
    uint32_t hash = __hashStrKey(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return false;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->lenStrKey; i++) {
        if (strcmp(map->nodes[hash]->rowsStrKey[i]->key, key) == 0) {
            return true;
        }
    }
    
    return false;
}

bool map_Exist_IntKey(Map *map, int64_t key)
{
    if (map == NULL || map->len == 0) {
        return false;
    }
    
    uint32_t hash = __hashInt64(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return false;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->lenIntKey; i++) {
        if (map->nodes[hash]->rowsIntKey[i]->key == key) {
            return true;
        }
    }
    
    return false;
}

bool map_Exist_RealKey(Map *map, double key)
{
    if (map == NULL || map->len == 0) {
        return false;
    }
    
    uint32_t hash = __hashReal(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return false;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->lenRealKey; i++) {
        if (u_IsDoubleEq(map->nodes[hash]->rowsRealKey[i]->key, key)) {
            return true;
        }
    }
    
    return false;
}

bool map_Remove_StrKey(Map *map, const char *key)
{
    if (map == NULL || key == NULL || map->len == 0) {
        return false;
    }
    
    uint32_t hash = __hashStrKey(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return false;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->lenStrKey; i++) {
        if (strcmp(map->nodes[hash]->rowsStrKey[i]->key, key) == 0) {
            __nodePairDestroyStrKey(map->nodes[hash]->rowsStrKey[i]);
            
            memmove(   &(map->nodes[hash]->rowsStrKey[i])
                     , &(map->nodes[hash]->rowsStrKey[i + 1])
                     , (map->nodes[hash]->lenStrKey - (i + 1)) * sizeof(void*));

            map->nodes[hash]->lenStrKey -= 1;
            return true;
        }
    }
    
    return false;
}

bool map_Remove_IntKey(Map *map, int64_t key)
{
    if (map == NULL || map->len == 0) {
        return false;
    }
    
    uint32_t hash = __hashInt64(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return false;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->lenIntKey; i++) {
        if (map->nodes[hash]->rowsIntKey[i]->key == key) {
            __nodePairDestroyIntKey(map->nodes[hash]->rowsIntKey[i]);
            
            memmove(   &(map->nodes[hash]->rowsIntKey[i])
                     , &(map->nodes[hash]->rowsIntKey[i + 1])
                     , (map->nodes[hash]->lenIntKey - (i + 1)) * sizeof(void*));

            map->nodes[hash]->lenIntKey -= 1;
            return true;
        }
    }
    
    return false;
}

bool map_Remove_RealKey(Map *map, double key)
{
    if (map == NULL || map->len == 0) {
        return false;
    }
    
    uint32_t hash = __hashReal(key, map->len);
    
    if (map->nodes[hash] == NULL) {
        return false;
    }
    
    for (uint32_t i = 0; i < map->nodes[hash]->lenRealKey; i++) {
        if (u_IsDoubleEq(map->nodes[hash]->rowsRealKey[i]->key, key)) {
            __nodePairDestroyRealKey(map->nodes[hash]->rowsRealKey[i]);
            
            memmove(   &(map->nodes[hash]->rowsRealKey[i])
                     , &(map->nodes[hash]->rowsRealKey[i + 1])
                     , (map->nodes[hash]->lenRealKey - (i + 1)) * sizeof(void*));

            map->nodes[hash]->lenRealKey -= 1;
            return true;
        }
    }
    
    return false;
}

uint32_t map_GetTotalCount_StrKeys(Map *map)
{
    if (map == NULL || map->len == 0) {
        return 0;
    }
    
    uint32_t result = 0;
    
    for (uint32_t i = 0; i < map->len; i++) {
        MapNode *item = map->nodes[i];
        result += item->lenStrKey;
    }
    
    return result;
}

uint32_t  map_GetTotalCount_IntKeys(Map *map)
{
    if (map == NULL || map->len == 0) {
        return 0;
    }
    
    uint32_t result = 0;
    
    for (uint32_t i = 0; i < map->len; i++) {
        MapNode *item = map->nodes[i];
        result += item->lenIntKey;
    }
    
    return result;
}

uint32_t  map_GetTotalCount_RealKeys(Map *map)
{
    if (map == NULL || map->len == 0) {
        return 0;
    }
    
    uint32_t result = 0;
    
    for (uint32_t i = 0; i < map->len; i++) {
        MapNode *item = map->nodes[i];
        result += item->lenRealKey;
    }
    
    return result;
}

uint32_t  map_GetTotalCount_AllKeys(Map *map)
{
    if (map == NULL || map->len == 0) {
        return 0;
    }
    
    return    map_GetTotalCount_StrKeys(map)
            + map_GetTotalCount_IntKeys(map)
            + map_GetTotalCount_RealKeys(map);
}

void map_DebugPrint(Map *map)
{
    if (map == NULL) {
        return;
    }
    
    printf("Map size nodes: %u\n", map->len);
    
    uint32_t i, j;
    
    for (i = 0; i < map->len; i++) {
        if (map->nodes[i] != NULL) {
            printf("[%u]STR   len: %u, size: %u ", i, map->nodes[i]->lenStrKey, map->nodes[i]->sizeStrKey);
            for (j = 0; j < map->nodes[i]->lenStrKey; j++) {
                printf("'%s' ", (char *) map->nodes[i]->rowsStrKey[j]->key);
            }
            printf("\n[%u]INT   len: %u, size: %u ", i, map->nodes[i]->lenIntKey, map->nodes[i]->sizeIntKey);
            for (j = 0; j < map->nodes[i]->lenIntKey; j++) {
                printf("'%ld' ", map->nodes[i]->rowsIntKey[j]->key);
            }
            printf("\n[%u]REAL  len: %u, size: %u ", i, map->nodes[i]->lenRealKey, map->nodes[i]->sizeRealKey);
            for (j = 0; j < map->nodes[i]->lenRealKey; j++) {
                printf("'%.3f' ", map->nodes[i]->rowsRealKey[j]->key);
            }
        }
        else {
            printf("[%u] = NULL", i);
        }
        
        printf("\n");
    }
}