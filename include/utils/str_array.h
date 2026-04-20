/* 
 * File:   str_array.h
 * Author: sk
 *
 * Created on 6 июля 2024 г., 12:53
 */
#ifndef STR_ARRAY_H
#define STR_ARRAY_H

#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <strings.h>
#include <stdarg.h>
#include <ctype.h>
#include "../global.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t len, size;
    char **list;
} StrArray;

StrArray *sa_Create();
StrArray *sa_CreateFromSrc(StrArray *src);
StrArray *sa_CreateStartSize(uint32_t size);
void      sa_Add(StrArray *sa, const char *add);
void      sa_AddSrc(StrArray *sa, char *add);
void      sa_AddByFmt(StrArray *sa, char *fmt, ...);
void      sa_Destroy(StrArray *sa);
char     *sa_Get(StrArray *sa, uint32_t index);
void      sa_DebugPrint(StrArray *sa);
bool      sa_Exists(StrArray *sa, const char *find);
bool      sa_ExistsICase(StrArray *sa, const char *find);
bool      sa_Includes(StrArray *sa, const char *find);
bool      sa_IncludesICase(StrArray *sa, const char *find);
bool      sa_TrimAll(StrArray *sa);

#ifdef __cplusplus
}
#endif

#endif /* STR_ARRAY_H */

