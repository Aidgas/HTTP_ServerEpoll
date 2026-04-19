/* 
 * File:   UtilsString.h
 * Author: sk
 *
 * Created on January 26, 2024, 1:06 PM
 */

#ifndef UTILSSTRING_H
#define UTILSSTRING_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdarg.h>

#include "../global.h"
#include "../utils/ptr_array.h"
#include "../utils/map/map_u32_u32.h"
#include "../utils/str_array.h"
#include "../utils/str_buf.h"

#ifdef __cplusplus
extern "C" {
#endif
    

uint32_t    ustr_StrTrim(char *str);
/* Если length = 0, то до конца строки */
char       *ustr_StrSubstr(const char *string, int position, int length);
char       *ustr_StrReplace(const char *src, int position, int length, const char *string);
char       *ustr_StrNew(const char *src);
char       *ustr_StrNew_2(const char *src, uint32_t len_src);
char       *ustr_StrNewTwoStr(const char *s1, const char *s2);
char       *ustr_StrNewThreeStr(const char *s1, const char *s2, const char *s3);
char       *ustr_StrNewLimit(const char *src, uint32_t limitCopy);
char       *ustr_StrNewLimit_2(const char *src, uint32_t len_src, uint32_t limitCopy);
void        ustr_StrReplace_2(char **src, int* len_src, int position, int length, const char *string);
void        ustr_StrReplace_3(char **src, int position, int length, const char *string);
char       *ustr_IntToStr(int n, const char *prefix, int len_prefix);
const char *ustr_GetFilenameExt(const char *filename);

/*
 * limit = 0 это безлимит
 * return PArray <char *>
 */
StrArray *ustr_StrSplit(const char *_str, char delimeter, unsigned int limit);

/*
 * Return string allocated in memory
 */
char *ustr_HumanSize(uint64_t bytes);

size_t    ustr_Utf8Len(const char *s);
char     *ustr_Utf8Replace(char *needle, char *replace, char *haystack);
char     *ustr_Utf8ReplaceAll(char *needle, char *replace, char *haystack);
bool      ustr_Utf8Validate(const char * s);
uint32_t *ustr_Utf8_To_Utf32(const char* text);
uint32_t *ustr_Utf8_To_Utf32_v2(const char* text, size_t *lenUtf8);
size_t    ustr_StrLenUtf32(const uint32_t* str);
size_t    ustr_StrLenUtf32AsUtf8(const uint32_t* textUtf32);
size_t    ustr_StrLenUtf32AsUtf8_2(const uint32_t* textUtf32, uint32_t limit);
uint32_t *ustr_Utf32StrSubstr(const uint32_t *string, int position, int length);
char     *ustr_Utf32_To_Utf8(const uint32_t* text);
char     *ustr_Utf32_To_Utf8_2(const uint32_t* text, uint32_t limit);
char     *ustr_charUtf32_To_Utf8(const uint32_t charConvert);
char     *ustr_Str32_SubStr8(const char* text, int32_t start_posIN32, int32_t end_posIN32);
char     *ustr_Str32_GetCharStr8(const char* text, uint32_t pos);
bool      ustr_Utf32_CmpICaseInFormatStr8(const char* v1, const char* v2);
bool      ustr_Utf32_StartsWithIgnoreCaseInFormatStr8(const char* pre, const char* str);
bool      ustr_Utf32_EndsWithIgnoreCaseInFormatStr8(const char* end, const char* str);
bool      ustr_Utf32_HaveIgnoreCaseInFormatStr8(const char* search, const char* str);


bool ustr_initMapperUtf(const char *fileName);
void ustr_freeMapperUtf();

bool ustr_testUtf32_UpperOrLowerCaseChar(uint32_t charUint32_1, uint32_t charUint32_2);

char *ustr_RandString(uint16_t length);
char *ustr_RandStringAZ(uint16_t length);
char *ustr_RandStringAZ_Digit(uint16_t length);
char *ustr_RandStringDigit(uint16_t length);

bool  ustr_StartsWith(const char *pre, const char *str);
bool  ustr_EndWith(const char *end, const char *str);
 
char *ustr_FromFmt(const char *fmt, ...);
char *ustr_Insert(char *original, const char *insert, int position);
char *ustr_Utf8_Insert(char *original, const char *insert, int position);
char *ustr_GetUuid();
void  ustr_RemoveChars(char *str, char garbage);

bool  ustr_ValidateEmail(const char *value);

/* Need free result */
char *ustr_StrArrayToStringWithSeparator(StrArray *strArray, char *separatorStr);

/*
\' 	single quote 	byte 0x27 in ASCII encoding
\" 	double quote 	byte 0x22 in ASCII encoding
\? 	question mark 	byte 0x3f in ASCII encoding
\\ 	backslash 	byte 0x5c in ASCII encoding
\a 	audible bell 	byte 0x07 in ASCII encoding
\b 	backspace 	byte 0x08 in ASCII encoding
\f 	form feed - new page 	byte 0x0c in ASCII encoding
\n 	line feed - new line 	byte 0x0a in ASCII encoding
\r 	carriage return 	byte 0x0d in ASCII encoding
\t 	horizontal tab 	byte 0x09 in ASCII encoding
\v 	vertical tab 	byte 0x0b in ASCII encoding 
 */
char *ustr_ConvertSpecialChars(const char *src);

bool    ustr_HaveOnlyDigis(const char *src);
int32_t ustr_StrPos(char *src, int lenHaystack, const char *needle, int startPos);

#ifdef __cplusplus
}
#endif

#endif /* UTILSSTRING_H */

