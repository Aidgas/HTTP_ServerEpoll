#include "global.h"

/*
 * realloc возвращает NULL в случае ошибки, так что вам всегда следует
   проверять возвращаемое значение realloc на валидность. К сожалению, это
   является наиболее частой причиной утечек памяти (которые, в свою
   очередь, являются причиной атак DDoS). Если reallocf() возвращает NULL,
   исходный указатель по-прежнему является валидным. Часто разработчики
   забывают этот принцип и просто делают что-то вроде этого:

        ptr = reallocf(ptr, newsize);
 * 
 * Когда realloc() возвращает NULL, вы теряете вашу ссылку на предыдущее
   выделение памяти. FreeBSD предоставляет удобную функцию, reallocf(),
 */
void *g_Reallocf(void *ptr, size_t size) {
    void *newptr = realloc(ptr, size);
    if (NULL == newptr) {
        free(ptr);
        perror("error reallocf\n");
        abort();
    }
    return newptr;
}
//------------------------------------------------------------------------------
void *g_Mallocf(size_t size) {
    void *p = malloc(size);
    if (! p && size != 0) {
        perror("error mallocf\n");
        abort();
    }
    return p;
}
//------------------------------------------------------------------------------
void *g_Callocf(size_t nmemb, size_t size) {
    void *p = calloc(nmemb, size);
    if (! p && size != 0) {
        perror("error callocf\n");
        abort();
    }
    return p;
}