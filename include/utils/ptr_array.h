/* 
 * File:   PointerArray.h
 * Author: sk
 *
 * Created on January 29, 2024, 6:00 AM
 */

#ifndef PTR_ARRAY_H
#define PTR_ARRAY_H

#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "../global.h"

#ifdef __cplusplus
extern "C" {
#endif
    
typedef struct {
    uint32_t len, size;
    void **list;
    void (*funDestroyValue)(void*);
} PArray;

PArray *pa_Create(void (*funDestroyValue)(void*));
PArray *pa_CreateStartSize(uint32_t size, void (*funDestroyValue)(void*));
bool    pa_Add(PArray *pa, void *add);
void    pa_Destroy(PArray *pa, bool useFree);
void   *pa_Get(PArray *pa, uint32_t index);
void   *pa_PopFront(PArray *pa);
void   *pa_PopBack(PArray *pa);
void    pa_Remove(PArray *pa, uint32_t index, bool useFree);
void    pa_RemoveLast(PArray *pa, bool useFree);
bool    pa_ExistsKey(PArray *pa, uint32_t index);
bool    pa_UpdateValue(PArray *pa, uint32_t index, bool useFree, void *value);
void    pa_SetAllNullValue(PArray *pa);
void    pa_RemoveDiplicated(PArray *pa);

#ifdef __cplusplus
}
#endif

#endif /* PTR_ARRAY_H */

