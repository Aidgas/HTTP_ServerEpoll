#include "ptr_array.h"

#define POINTER_ARRAY_START_SIZE      12

//------------------------------------------------------------------------------
PArray *pa_Create(void (*funDestroyValue)(void*))
{
    PArray *result = g_Mallocf(sizeof(PArray));
    result->len  = 0;
    result->size = 0;
    result->list = NULL;
    result->funDestroyValue = funDestroyValue;
    
    return result;
}
//------------------------------------------------------------------------------
PArray *pa_CreateStartSize(uint32_t size, void (*funDestroyValue)(void*))
{
    PArray *result = g_Mallocf( sizeof(PArray) );
    result->len  = 0;
    result->size = 0;
    result->list = NULL;
    result->funDestroyValue = funDestroyValue;
    
    if (size > 0) {
        result->list = g_Mallocf(size * sizeof(void*));
        result->size = size;
    }
    
    return result;
}
//------------------------------------------------------------------------------
bool pa_Add(PArray *pa, void *add)
{
    if (pa == NULL) {
        return false;
    }
    
    if (pa->size == 0) {
        pa->list = g_Mallocf( POINTER_ARRAY_START_SIZE * sizeof(void*));
        pa->size = POINTER_ARRAY_START_SIZE;
    }
    else {
        if (pa->len + 1 > pa->size) {
            pa->size += 10;
            pa->list = g_Reallocf(pa->list, pa->size * sizeof(void*));
        }
    }
    
    pa->list[ pa->len++ ] = add;
    return true;
}
//------------------------------------------------------------------------------
void pa_Destroy(PArray *pa, bool useFree)
{
    if (pa == NULL) {
        return;
    }
    
    if (pa->funDestroyValue != NULL) {
        while (pa->len) {
            pa->funDestroyValue(pa->list[ --pa->len ]);
        }
    }
    else if (useFree) {
        while (pa->len) {
            free(pa->list[ --pa->len ]);
        }
    }
    
    free(pa->list);
    free(pa);
}
//------------------------------------------------------------------------------
void *pa_Get(PArray *pa, uint32_t index)
{
    if (pa == NULL) {
        return NULL;
    }
    
    for (uint32_t i = 0; i < pa->len; i++) {
        if (i == index) {
            return pa->list[i];
        }
    }

    return NULL;
}
//------------------------------------------------------------------------------
void *pa_PopFront(PArray *pa)
{
    if (pa == NULL || pa->len == 0) {
        return NULL;
    }
    
    if (pa->len == 1) {
        void *result = pa->list[0];
        pa->len = 0;
        
        return result;
    }
    else {
        void *result = pa->list[0];
        
        memmove(  &(pa->list[0])
                , &(pa->list[1])
                , (pa->len - 1) * sizeof(void*));
        pa->len--;
        return result;
    }
}
//------------------------------------------------------------------------------
void *pa_PopBack(PArray *pa)
{
    if (pa == NULL || pa->len == 0) {
        return NULL;
    }
    
    void *result = pa->list[pa->len - 1];
    pa->len--;

    return result;
}
//------------------------------------------------------------------------------
void pa_Remove(PArray *pa, uint32_t index, bool useFree)
{
    if (pa == NULL || index > pa->len - 1) {
        return;
    }
    
    // last ?
    if (index == pa->len - 1) {
        if (pa->funDestroyValue != NULL) {
            pa->funDestroyValue(pa->list[pa->len - 1]);
        }
        else if (useFree) {
            free(pa->list[pa->len - 1]);
        }
        
        pa->len--;
    }
    else {
        if (pa->funDestroyValue != NULL) {
            pa->funDestroyValue(pa->list[index]);
        }
        else if (useFree) {
            free(pa->list[index]);
        }
        
        memmove(   &(pa->list[index])
                 , &(pa->list[index + 1])
                 , (pa->len - index - 1) * sizeof(void*));

        pa->len--;
    }
}
//------------------------------------------------------------------------------
void pa_RemoveLast(PArray *pa, bool useFree)
{
    if (pa == NULL || pa->len == 0) {
        return;
    }
    
    if (pa->funDestroyValue != NULL) {
        pa->funDestroyValue(pa->list[pa->len - 1]);
    }
    else if (useFree) {
        free(pa->list[pa->len - 1]);
    }

    pa->len--;
}
//------------------------------------------------------------------------------
bool pa_ExistsKey(PArray *pa, uint32_t index)
{
    return pa != NULL && index < pa->len;
}
//------------------------------------------------------------------------------
bool pa_UpdateValue(PArray *pa, uint32_t index, bool useFree, void *value)
{
    if (pa == NULL || index >= pa->len) {
        return false;
    }
    
    if (pa->list[index] != NULL) {
        if (pa->funDestroyValue != NULL) {
            pa->funDestroyValue(pa->list[index]);
        }
        else if (useFree) {
            free(pa->list[index]);
        }
        
        pa->list[index] = NULL;
    }
    
    pa->list[index] = value;
}
//------------------------------------------------------------------------------
void pa_SetAllNullValue(PArray *pa)
{
    if (pa == NULL || pa->len == 0) {
        return;
    }
    
    for (uint32_t i = 0; i < pa->len; i++) {
        pa->list[i] = NULL;
    }
}
//------------------------------------------------------------------------------
void pa_RemoveDiplicated(PArray *pa)
{
    if (pa == NULL) {
        return;
    }
    
    PArray *newList = pa_Create(NULL);
    bool found;
    
    for (uint32_t j, i = 0; i < pa->len; i++) {
        found = false;
        
        for(j = 0; j < newList->len; j++) {
            if (pa->list[i] == newList->list[j]) {
                found = true;
                break;
            }
        }
        
        if (! found) {
            pa_Add(newList, pa->list[i]);
        }
    }
    
    free(pa->list);
    pa->list  = newList->list;
    pa->len   = newList->len;
    pa->size  = newList->size;
    
    newList->list = NULL;
    free(newList);
}
//------------------------------------------------------------------------------