/* 
 * File:   global.h
 * Author: sk
 *
 * Created on February 2, 2024, 9:35 AM
 */

#ifndef GLOBAL_H
#define GLOBAL_H

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif
    
void *g_Reallocf(void *ptr, size_t size);
void *g_Mallocf(size_t size);
void *g_Callocf(size_t nmemb, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* GLOBAL_H */

