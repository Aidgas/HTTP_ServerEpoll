#include "pthread_lock.h"

#define TYPE_RECORD__READ        1
#define TYPE_RECORD__WRITE       2

typedef struct {
    uint8_t typeRecord;
    uint32_t lineSource;
    char *fileName;
} ItemLockLog;

static pthread_rwlock_t __lock;
MapU64R *__lockLog;

//------------------------------------------------------------------------------
static ItemLockLog *__ill_Create(uint8_t typeRecord, const char *fileName, uint32_t lineSource)
{
    ItemLockLog *result  = g_Mallocf(sizeof(ItemLockLog));
    result->typeRecord   = typeRecord;
    result->fileName     = ustr_StrNew(fileName);
    result->lineSource   = lineSource;
    
    return result;
}

static void __ill_Destroy(ItemLockLog *ill)
{
    if (ill == NULL) {
        return;
    }
    
    free(ill->fileName);
    free(ill);
}
//------------------------------------------------------------------------------
void pth_LockInit()
{
    pthread_rwlock_init(&__lock, NULL);
    __lockLog = mapU64Ref_Create();
}

int pth_Lock_READ(pthread_rwlock_t *lock, uint32_t lineSource, const char *fileName)
{
#if PTHREAD_LOCK__DETECT_DEADLOCKS
    uint64_t timeNowMs = dt_GetTimestampsInMilliseconds();
    int resultTryrdlock = pthread_rwlock_tryrdlock(lock);
    
    while (resultTryrdlock != 0) {
        usleep(PTHREAD_LOCK__MAX_LIMIT_WAIT_STEP_IN_MS);
        
        if (dt_GetTimestampsInMilliseconds() - timeNowMs > PTHREAD_LOCK__MAX_LIMIT_WAIT_IN_MS) {
            fprintf(stderr, "pth_Lock_READ: Error wait time\n");
            
            PArray *list = mapU64Ref_GetValue(__lockLog, (uintptr_t)(void*) lock);
            
            if (list != NULL) {
                printf("count lock: %u", list->len);
                for (uint32_t f = 0; f < list->len; f++) {
                    ItemLockLog *item = list->list[f];

                    printf("[%u] line: %u, fun: %s\n", f, item->lineSource, item->fileName);
                }
            }
            else {
                printf("Lock_READ line: %u, fun: %s\n", lineSource, fileName);
            }
            
            exit( EXIT_FAILURE );
        }
        
        resultTryrdlock = pthread_rwlock_tryrdlock(lock);
    }
    
    ItemLockLog *add = __ill_Create(TYPE_RECORD__READ, fileName, lineSource);
    
    // ++ === ADD RECORD IN LIST =============
    pthread_rwlock_wrlock(&__lock);
    
    PArray *list = mapU64Ref_GetValue(__lockLog, (uintptr_t)(void*) lock);
    
    if (list == NULL) {
        PArray *newList = pa_Create((void(*)(void*)) &__ill_Destroy);
        pa_Add(newList, add);
        mapU64Ref_Set(__lockLog, (uintptr_t)(void*) lock, newList, (void(*)(void*)) &pa_Destroy);
    }
    else {
        if (list->len + 1 > PTHREAD_LOCK__MAX_LIMIT_COUNT_LOCK) {
            fprintf(stderr, "pth_Lock_READ: Error limit count lock\n");
            
            printf("count lock: %u", list->len);
            for (uint32_t f = 0; f < list->len; f++) {
                ItemLockLog *item = list->list[f];
                
                printf("[%u] line: %u, fun: %s\n", f, item->lineSource, item->fileName);
            }
            
            exit( EXIT_FAILURE );
        }
        
        pa_Add(list, add);
    }
    
    pthread_rwlock_unlock(&__lock);
    // -- === ADD RECORD IN LIST =============
#else
    return pthread_rwlock_rdlock(lock);
#endif
}

int pth_Lock_WRITE(pthread_rwlock_t *lock, uint32_t lineSource, const char *fileName)
{
#if PTHREAD_LOCK__DETECT_DEADLOCKS
    uint64_t timeNowMs = dt_GetTimestampsInMilliseconds();
    int resultTryrdlock = pthread_rwlock_trywrlock(lock);
    
    while (resultTryrdlock != 0) {
        usleep(PTHREAD_LOCK__MAX_LIMIT_WAIT_STEP_IN_MS);
        
        if (dt_GetTimestampsInMilliseconds() - timeNowMs > PTHREAD_LOCK__MAX_LIMIT_WAIT_IN_MS) {
            fprintf(stderr, "pth_Lock_WRITE: Error wait time\n");
            
            PArray *list = mapU64Ref_GetValue(__lockLog, (uintptr_t)(void*) lock);
            
            if (list != NULL) {
                printf("count lock: %u", list->len);
                for (uint32_t f = 0; f < list->len; f++) {
                    ItemLockLog *item = list->list[f];

                    printf("[%u] line: %u, fun: %s\n", f, item->lineSource, item->fileName);
                }
            }
            else {
                printf("Lock_WRITE line: %u, fun: %s\n", lineSource, fileName);
            }
            
            exit(EXIT_FAILURE);
        }
        
        resultTryrdlock = pthread_rwlock_trywrlock(lock);
    }
    
    ItemLockLog *add = __ill_Create(TYPE_RECORD__WRITE, fileName, lineSource);
    
    // ++ === ADD RECORD IN LIST =============
    pthread_rwlock_wrlock(&__lock);
    
    PArray *list = mapU64Ref_GetValue(__lockLog, (uintptr_t)(void*) lock);
    
    if (list == NULL) {
        PArray *newList = pa_Create((void(*)(void*)) &__ill_Destroy);
        pa_Add(newList, add);
        mapU64Ref_Set(__lockLog, (uintptr_t)(void*) lock, newList, (void(*)(void*)) &pa_Destroy);
    }
    else {
        if (list->len + 1 > PTHREAD_LOCK__MAX_LIMIT_COUNT_LOCK) {
            fprintf(stderr, "pth_Lock_WRITE: Error limit count lock\n");
            
            printf("count lock: %u", list->len);
            for (uint32_t f = 0; f < list->len; f++) {
                ItemLockLog *item = list->list[f];
                
                printf("[%u] line: %u, fun: %s\n", f, item->lineSource, item->fileName);
            }
            
            exit(EXIT_FAILURE);
        }
        
        pa_Add(list, add);
    }
    
    pthread_rwlock_unlock(&__lock);
    // -- === ADD RECORD IN LIST =============
#else
    return pthread_rwlock_wrlock(lock);
#endif
}

int pth_Lock_FREE(pthread_rwlock_t *lock, uint32_t lineSource, const char *fileName)
{
    int res = pthread_rwlock_unlock(lock);
    
    // ++ === CLEAN RECORDS =============
    pthread_rwlock_wrlock(&__lock);
    PArray *list = mapU64Ref_GetValue(__lockLog, (uintptr_t)(void*) lock);
    
    if (list != NULL) {
        ItemLockLog *item = pa_PopBack(list);
        __ill_Destroy(item);
        
        if (list->len == 0) {
            mapU64Ref_Remove(__lockLog, (uintptr_t)(void*) lock);
        }
    }
    pthread_rwlock_unlock(&__lock);
    // -- === CLEAN RECORDS =============
    
    return res;
}