#include "str_array.h"

#define STRING_ARRAY_START_SIZE        2

StrArray *sa_Create()
{
    StrArray *result = g_Mallocf(sizeof(StrArray));
    result->len = 0;
    result->size = 0;
    result->list = NULL;

    return result;
}

StrArray *sa_CreateFromSrc(StrArray *src)
{
    StrArray *result = g_Mallocf(sizeof(StrArray));
    result->len = 0;
    result->size = 0;
    result->list = NULL;
    
    if (src != NULL) {
        for (uint32_t i = 0; i < src->len; i++) {
            sa_Add(result, src->list[i]);
        }
    }
    
    return result;
}

StrArray *sa_CreateStartSize(uint32_t size)
{
    StrArray *result = g_Mallocf(sizeof(StrArray));
    
    result->len = 0;
    result->size = 0;
    result->list = NULL;
    
    if (size > 0) {
        result->size = size;
        result->list = (char **) g_Mallocf(size * sizeof(char*));
    }
    return result;
}

void sa_Add(StrArray *sa, const char *add)
{
    if (sa == NULL) {
        return;
    }
        
    if (sa->size == 0) {
        sa->list = (char **) g_Mallocf(STRING_ARRAY_START_SIZE * sizeof(char*));
        sa->size = STRING_ARRAY_START_SIZE;
    }
    else {
        if (sa->len + 1 > sa->size) {
            sa->size += 10;
            sa->list = (char **) g_Reallocf(sa->list, sa->size * sizeof(char*));
        }
    }
    
    uint32_t lenKey = strlen(add);
    
    char *save = (char*) g_Mallocf(lenKey + 1);
    memcpy(save, add, lenKey);
    save[lenKey] = '\0';

    sa->list[ sa->len++ ] = save;
}

void sa_AddSrc(StrArray *sa, char *add)
{
    if (sa == NULL) {
        return;
    }
        
    if (sa->size == 0) {
        sa->list = (char **) g_Mallocf(STRING_ARRAY_START_SIZE * sizeof(char*));
        sa->size = STRING_ARRAY_START_SIZE;
    }
    else {
        if (sa->len + 1 > sa->size) {
            sa->size += 10;
            sa->list = (char **) g_Reallocf(sa->list, sa->size * sizeof(char*));
        }
    }
    
    sa->list[ sa->len++ ] = add;
}

void sa_AddByFmt(StrArray *sa, char *fmt, ...)
{
    if (sa == NULL) {
        return;
    }
    
    va_list args, argsc;

    va_start(args, fmt);
    va_copy(argsc, args) ;
    int size  = vsnprintf(NULL, 0, fmt, args)  + 1;
    char *buf = malloc(size);
    vsnprintf(buf, size, fmt, argsc);
    
    sa_AddSrc(sa, buf);
    
    va_end(args);
    va_end(argsc);
}

void sa_Destroy(StrArray *sa)
{
    if (sa == NULL) { 
        return;
    }

    for (uint32_t i = 0; i < sa->len; i++) {
        free(sa->list[i]);
    }
    
    free(sa->list);
    free(sa);
}

char *sa_Get(StrArray *sa, uint32_t index)
{
    if (sa == NULL || index >= sa->len) { 
        return NULL;
    }
    
    return sa->list[index];
}

void sa_DebugPrint(StrArray *sa)
{
    if (sa == NULL) { 
        return;
    }
    
    for (uint32_t i = 0; i < sa->len; i++) {
        printf("[%u] %s\n", i, sa->list[i]);
    }
}

bool sa_Exists(StrArray *sa, const char *find)
{
    if (sa == NULL) { 
        return false;
    }
    
    for (uint32_t i = 0; i < sa->len; i++) {
        if ( strcmp(find, sa->list[i]) == 0 ) {
            return true;
        }
    }
    
    return false;
}

bool sa_ExistsICase(StrArray *sa, const char *find)
{
    if (sa == NULL) { 
        return false;
    }
    
    for (uint32_t i = 0; i < sa->len; i++) {
        if ( strcasecmp(find, sa->list[i]) == 0 ) {
            return true;
        }
    }
    
    return false;
}

bool sa_Includes(StrArray *sa, const char *find)
{
    if (sa == NULL) { 
        return false;
    }
    
    for (uint32_t i = 0; i < sa->len; i++) {
        if (strcmp(sa->list[i], find) == 0) {
            return true;
        }
    }
    
    return false;
}

bool sa_IncludesICase(StrArray *sa, const char *find)
{
    if (sa == NULL) { 
        return false;
    }
    
    for (uint32_t i = 0; i < sa->len; i++) {
        if (strcasecmp(sa->list[i], find) == 0) {
            return true;
        }
    }
    
    return false;
}

static void  __ustr_StrTrim(char *str) 
{
    if (str == NULL) {
        return;
    }
    
    uint32_t start = 0
      , len = strlen(str)
      , end = len - 1;

    if (len == 0) {
        return;
    }
    
    // Remove leading whitespace
    while (isspace(str[start])) {
        start++;
    }

    // Remove trailing whitespace
    while (end > start && isspace(str[end])) {
        end--;
    }

    // If the string was trimmed, adjust the null terminator
    if (start > 0 || end < (len - 1)) {
        memmove(str, str + start, end - start + 1);
        str[end - start + 1] = '\0';
        return;
    }
}

bool sa_TrimAll(StrArray *sa)
{
    if (sa == NULL) { 
        return false;
    }
    
    for (uint32_t i = 0; i < sa->len; i++) {
        __ustr_StrTrim(sa->list[i]);
    }
    
    return true;
}