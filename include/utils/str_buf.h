#ifndef _STR_BUF_H_
#define _STR_BUF_H_

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>

#include "../global.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t len, size;
    char *buf;
} StrBuf;

StrBuf   *sbuf_Create();
StrBuf   *sbuf_Create_2(StrBuf *strBuf);
StrBuf   *sbuf_Create_3(char *src);
StrBuf   *sbuf_CreateFromStr(const char *str);
void      sbuf_Destroy(StrBuf *b);

void      sbuf_Add(StrBuf *b, const char *data, uint32_t len);
void      sbuf_AddChar(StrBuf *b, const char ch);
void      sbuf_AddStr(StrBuf *b, const char *data);
void      sbuf_AddByFmt(StrBuf *strBuf, char *fmt, ...);

void      sbuf_Insert(StrBuf *b, const char *insert, int position);
void      sbuf_InsertChar(StrBuf *b, const char ch, int position);

void      sbuf_Clean(StrBuf *b);
char     *sbuf_SubStr(StrBuf *b, uint32_t position, uint32_t length);
void      sbuf_Replace(StrBuf *b, uint32_t position, uint32_t length, const char *string);
void      sbuf_ReplaceAll(StrBuf *b, const char *string, uint32_t length, const char *new_string, uint32_t new_length);
void      sbuf_Trim(StrBuf *b);
/*
 * Удалить все символы из буфера, которые есть в <sequence>
 */
void      sbuf_RemoveChars(StrBuf *b, const char *sequence);
/*
 * Найдет первое совпадение. Вернет позицию начала совпадения или -1
 */
int32_t   sbuf_FindFirst(StrBuf *b, const char *search_string, uint32_t search_length, uint32_t start_pos, bool *foundResult);
char     *sbuf_ToString(StrBuf *b);

void      sbuf_DebugPrint(StrBuf *b);

#ifdef __cplusplus
}
#endif

#endif

