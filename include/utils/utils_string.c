#include "utils_string.h"

static MapU32U32 *mapUtfCaseLower = NULL;
static MapU32U32 *mapUtfCaseUpper = NULL;

uint32_t ustr_StrTrim(char *str) 
{
    if (str == NULL) {
        return 0;
    }
    
    uint32_t start = 0
      , len = strlen(str)
      , end = len - 1;

    if (len == 0) {
        return len;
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
        return end - start + 1;
    }

    return len;
}
//------------------------------------------------------------------------------
char *ustr_StrSubstr(const char *string, int position, int length)
{
    if (string == NULL) {
        return NULL;
    }
    
    if (length == 0) {
        length = strlen(string) - position;
    }
    
    char *p = (char *) g_Mallocf(length + 1);

    if (p == NULL) {
       printf("Unable to allocate memory.\n");
       exit(1);
    }

    memmove(p, string + position, length);
    p[length] = '\0';
    return p;
}
//------------------------------------------------------------------------------
char *ustr_StrReplace(const char *src, int position, int length, const char *string) 
{
    if (src == NULL) {
        return NULL;
    }
    
    int   len_string = strlen(string)
        , len_src = strlen(src)
        , new_len = (position + len_string + (len_src - (position + length)) );
    
    char *p = (char *) g_Mallocf(new_len + 1);

    if (p == NULL) {
       printf("Unable to allocate memory.\n");
       exit(1);
    }

    memmove(p, src, position);
    memmove(p + position, string, len_string);
    memmove(p + position + len_string, src + position + length, (len_src - (position + length)));
    
    *(p + new_len) = '\0';
    return p;
}
//------------------------------------------------------------------------------
char *ustr_StrNew(const char *src) 
{
    if (src == NULL) {
        return NULL;
    }
    
    uint32_t len_src = strlen(src);
    char *result = (char *) g_Mallocf(len_src + 1);
    memcpy(result, src, len_src);
    result[len_src] = '\0';
    
    return result;
}
//------------------------------------------------------------------------------
char *ustr_StrNew_2(const char *src, uint32_t len_src) 
{
    if (src == NULL) {
        return NULL;
    }
    
    char *result = (char *) g_Mallocf(len_src + 1);
    memcpy(result, src, len_src);
    result[len_src] = '\0';
    
    return result;
}
//------------------------------------------------------------------------------
char *ustr_StrNewTwoStr(const char *s1, const char *s2)
{
    if (s1 == NULL || s2 == NULL) {
        return NULL;
    }
    
    uint32_t len_s1 = strlen(s1);
    uint32_t len_s2 = strlen(s2);
    
    char *result = (char *) g_Mallocf(len_s1 + len_s2 + 1);
    memcpy(result, s1, len_s1);
    memcpy(result + len_s1, s2, len_s2);
    result[len_s1 + len_s2] = '\0';
    return result;
}
//------------------------------------------------------------------------------
char *ustr_StrNewThreeStr(const char *s1, const char *s2, const char *s3)
{
    if (s1 == NULL || s2 == NULL || s3 == NULL) {
        return NULL;
    }
    
    uint32_t len_s1 = strlen(s1);
    uint32_t len_s2 = strlen(s2);
    uint32_t len_s3 = strlen(s3);
    
    char *result = (char *) g_Mallocf(len_s1 + len_s2 + len_s3 + 1);
    memcpy(result, s1, len_s1);
    memcpy(result + len_s1, s2, len_s2);
    memcpy(result + len_s1 + len_s2, s3, len_s3);
    result[len_s1 + len_s2 + len_s3] = '\0';
    return result;
}
//------------------------------------------------------------------------------
char *ustr_StrNewLimit(const char *src, uint32_t limitCopy)
{
    if (src == NULL) {
        return NULL;
    }
    
    uint32_t len_src = strlen(src);
    char *result = (char *) g_Mallocf(len_src + 1);
    memcpy(result, src, len_src > limitCopy ? limitCopy : len_src);
    result[len_src > limitCopy ? limitCopy : len_src] = '\0';
    
    return result;
}
//------------------------------------------------------------------------------
char *ustr_StrNewLimit_2(const char *src, uint32_t len_src, uint32_t limitCopy)
{
    if (src == NULL) {
        return NULL;
    }
    
    char *result = (char *) g_Mallocf(len_src + 1);
    memcpy(result, src, len_src > limitCopy ? limitCopy : len_src);
    result[len_src > limitCopy ? limitCopy : len_src] = '\0';
    
    return result;
}
//------------------------------------------------------------------------------
void ustr_StrReplace_2(char **src, int* len_src, int position, int length, const char *string)
{
    int len_string, total_new_len, len_src_origin = *len_src;
    
    len_string = strlen(string);
    total_new_len = (position + len_string + (*len_src - (position + length)) );
    
    if (total_new_len > *len_src) {
        *src = (char *) g_Reallocf((void*) *src, total_new_len + 1);
        *len_src = total_new_len;
    }

    if (*src == NULL) {
       printf("Unable to allocate memory.\n");
       exit(1);
    }
    
    memmove(*src + position + len_string, *src + position + length, (len_src_origin - (position + length)));
    memmove(*src + position, string, len_string);
    
    (*src)[total_new_len] = '\0';
}
//------------------------------------------------------------------------------
void ustr_StrReplace_3(char **src, int position, int length, const char *string)
{
    int len_string, total_new_len, len_src_origin = strlen(*src);
    
    len_string = strlen(string);
    total_new_len = (position + len_string + (len_src_origin - (position + length)) );
    
    if (total_new_len > len_src_origin) {
        *src = (char *) g_Reallocf((void*) *src, total_new_len + 1);
    }

    if (*src == NULL) {
       printf("Unable to allocate memory.\n");
       exit(1);
    }
    
    memmove(*src + position + len_string, *src + position + length, (len_src_origin - (position + length)));
    memmove(*src + position, string, len_string);
    
    (*src)[total_new_len] = '\0';
}
//------------------------------------------------------------------------------
char *ustr_IntToStr(int n, const char *prefix, int len_prefix)
{
    char *result = NULL;
    if (prefix == NULL) {
        len_prefix = 0;
    }
    
    if (n >= 0 && n <= 9) {
        result = (char *) g_Mallocf(len_prefix + 1 + 1);
        
        if (prefix != NULL) {
            memcpy(result, prefix, len_prefix);
        }
        
             if (n == 0) { result[len_prefix] = '0'; }
        else if (n == 1) { result[len_prefix] = '1'; }
        else if (n == 2) { result[len_prefix] = '2'; }
        else if (n == 3) { result[len_prefix] = '3'; }
        else if (n == 4) { result[len_prefix] = '4'; }
        else if (n == 5) { result[len_prefix] = '5'; }
        else if (n == 6) { result[len_prefix] = '6'; }
        else if (n == 7) { result[len_prefix] = '7'; }
        else if (n == 8) { result[len_prefix] = '8'; }
        else if (n == 9) { result[len_prefix] = '9'; }
        result[len_prefix + 1] = '\0';
        
        return result;
    }
    else if (n >= 10 && n <= 19) {
        result = (char *) g_Mallocf(len_prefix + 2 + 1);
        
        if (prefix != NULL) {
            memcpy(result, prefix, len_prefix);
        }
        result[len_prefix] = '1';
        
             if (n == 10) { result[len_prefix + 1] = '0'; }
        else if (n == 11) { result[len_prefix + 1] = '1'; }
        else if (n == 12) { result[len_prefix + 1] = '2'; }
        else if (n == 13) { result[len_prefix + 1] = '3'; }
        else if (n == 14) { result[len_prefix + 1] = '4'; }
        else if (n == 15) { result[len_prefix + 1] = '5'; }
        else if (n == 16) { result[len_prefix + 1] = '6'; }
        else if (n == 17) { result[len_prefix + 1] = '7'; }
        else if (n == 18) { result[len_prefix + 1] = '8'; }
        else if (n == 19) { result[len_prefix + 1] = '9'; }
        result[len_prefix + 2] = '\0';
        
        return result;
    }
    else if (n >= 20 && n <= 29) {
        result = (char *) g_Mallocf(len_prefix + 2 + 1);
        
        if (prefix != NULL) {
            memcpy(result, prefix, len_prefix);
        }
        result[len_prefix] = '2';
        
             if (n == 20) { result[len_prefix + 1] = '0'; }
        else if (n == 21) { result[len_prefix + 1] = '1'; }
        else if (n == 22) { result[len_prefix + 1] = '2'; }
        else if (n == 23) { result[len_prefix + 1] = '3'; }
        else if (n == 24) { result[len_prefix + 1] = '4'; }
        else if (n == 25) { result[len_prefix + 1] = '5'; }
        else if (n == 26) { result[len_prefix + 1] = '6'; }
        else if (n == 27) { result[len_prefix + 1] = '7'; }
        else if (n == 28) { result[len_prefix + 1] = '8'; }
        else if (n == 29) { result[len_prefix + 1] = '9'; }
        result[len_prefix + 2] = '\0';
        
        return result;
    }

    int sign = n < 0 ? 1 : 0;
    unsigned int size, val = n < 0 ? n * -1 : n;
    
    if (val >= 10000)
    {
       if (val >= 10000000)
       {
          if (val >= 1000000000)
             size = 10;
          else if (val >= 100000000)
             size = 9;
          else
             size = 8;
       }
       else
       {
          if (val >= 1000000)
             size = 7;
          else if (val >= 100000)
             size = 6;
          else
             size = 5;
       }
    }
    else
    {
       if (val >= 100)
       {
          if (val >= 1000)
             size = 4;
          else
             size = 3;
       }
       else
       {
          if (val>=10)
             size = 2;
          else
             size = 1;
       }
    }

    result = (char *) g_Mallocf(len_prefix + sign + size + 1);
    
    if (prefix != NULL) {
        memcpy(result, prefix, len_prefix);
    }
    
    if (sign) {
        result[len_prefix] = '-';
    }

    char *d = result + len_prefix + sign + size - 1;
    while (val > 0)
    {
       *d-- = '0' + (val % 10);
       val /= 10;
    }
    
    result[len_prefix + sign + size] = '\0';
    return result;
}
//------------------------------------------------------------------------------
StrArray *ustr_StrSplit(const char *_str, char delimeter, unsigned int limit)
{
    if (_str == NULL) {
        return NULL;
    }
    
    int i = 0, len_str = strlen(_str), start_pos = 0;
    int len_tmp_str = 0;
    char *tmp_str   = NULL;
    StrArray *result  = sa_Create();

    /// parse _str
    for (i = 0; i < len_str; i++) {
        if (
               _str[i] == delimeter
            && (
                   limit == 0
                || (limit > 0 && limit > result->len + 1)
            )
        ) {
            if (len_tmp_str > 0) {
                
                tmp_str = g_Mallocf(len_tmp_str + 1);
                memcpy(tmp_str, _str + start_pos, len_tmp_str);
                
                tmp_str[ len_tmp_str ] = '\0';
                
                sa_AddSrc(result, tmp_str);
                tmp_str = NULL;
            }

            len_tmp_str  = 0;
            start_pos     = i + 1;
        }
        else {
            len_tmp_str += 1;
        }
    }

    if ( len_tmp_str > 0 ) {
        tmp_str = g_Mallocf(len_tmp_str + 1);
        memcpy(tmp_str, _str + start_pos, len_tmp_str);
        tmp_str[ len_tmp_str ] = '\0';
        
        sa_AddSrc(result, tmp_str);
    }
    
    return result;
}
//------------------------------------------------------------------------------
const char *ustr_GetFilenameExt(const char *filename)
{
    if (filename == NULL) {
        return NULL;
    }
    
    const char *dot = strrchr(filename, '.');
    if ( ! dot || dot == filename) 
        return "";
    return dot + 1;
}
//------------------------------------------------------------------------------
static char *suffix[] = {"B", "KB", "MB", "GB", "TB"};

char *ustr_HumanSize(uint64_t bytes)
{
    char length = sizeof(suffix) / sizeof(suffix[0]);
    int i = 0;
    double dblBytes = bytes;

    if (bytes > 1024) {
        for (i = 0; (bytes / 1024) > 0 && i< length - 1; i++, bytes /= 1024) {
            dblBytes = bytes / 1024.0;
        }
    }

    char output[200];
    snprintf(output, 200, "%.02lf %s", dblBytes, suffix[i]);
    return ustr_StrNew(output);
}
//------------------------------------------------------------------------------
size_t ustr_Utf8Len(const char *str)
{
    if (str == NULL) {
        return 0;
    }
    
    size_t length = 0;

    while ('\0' != *str) {
        if (0xf0 == (0xf8 & *str)) {
          /* 4-byte utf8 code point (began with 0b11110xxx) */
          str += 4;
        } else if (0xe0 == (0xf0 & *str)) {
          /* 3-byte utf8 code point (began with 0b1110xxxx) */
          str += 3;
        } else if (0xc0 == (0xe0 & *str)) {
          /* 2-byte utf8 code point (began with 0b110xxxxx) */
          str += 2;
        } else { /* if (0x00 == (0x80 & *s)) { */
          /* 1-byte ascii (began with 0b0xxxxxxx) */
          str += 1;
        }

        /* no matter the bytes we marched s forward by, it was
         * only 1 utf8 codepoint */
        length++;
    }
    
    return length;
}
//------------------------------------------------------------------------------
/*char *ustr_Utf8StrNCpy(char *dest, const char *src, size_t n)
{
    int k = n - 1;
    int i;
    if (n > 0) {
        dest[k] = 0;
        strncpy(dest, src, n);

        if (dest[k] & 0x80) { // Last byte has been overwritten

            for (i = k; (i > 0) && ((k - i) < 3) && ((dest[i] & 0xC0) == 0x80); i--);

            switch (k - i) {
                case 0:                                 dest[i] = '\0'; break;
                case 1:  if ( (dest[i] & 0xE0) != 0xC0) dest[i] = '\0'; break;
                case 2:  if ( (dest[i] & 0xF0) != 0xE0) dest[i] = '\0'; break;
                case 3:  if ( (dest[i] & 0xF8) != 0xF0) dest[i] = '\0'; break;
            }
        }
  }
  return dest;
}*/
//------------------------------------------------------------------------------
char *ustr_Utf8Replace(char *needle, char *replace, char *haystack)
{
    size_t len_replace = strlen(replace),
           len_needle  = strlen(needle),
           len         = strlen(haystack);
    
    int32_t diff = (int32_t) (len_replace - len_needle);
    
    char *new_string = calloc((len + diff + 1), sizeof(char));
    
    char *pos = strstr(haystack, needle);
    
    if (pos == NULL) {
        strcpy(new_string, haystack);
        return new_string;
    }
    
    size_t num_shifts = pos - haystack;
    
    // Add begining of the string
    memcpy(new_string, haystack, num_shifts);
    
    // Copy the replacement in place of the needle
    memcpy(new_string + num_shifts, replace, len_replace);
    
    // Copy the remainder of the initial string
    memcpy(new_string + num_shifts + len_replace, pos + len_needle, len - num_shifts - len_needle);
    
    return new_string;
}
//------------------------------------------------------------------------------
char *ustr_Utf8ReplaceAll(char *needle, char *replace, char *haystack)
{
    char *new_string     = ustr_Utf8Replace(needle, replace, haystack),
         *old_new_string = NULL;
    
    while (strstr(new_string, needle) != NULL) {
        old_new_string  = new_string;
        new_string      = ustr_Utf8Replace(needle, replace, new_string);
        free(old_new_string);
    }
    
    return new_string;
}
//------------------------------------------------------------------------------
bool ustr_Utf8Validate(const char * s)
{
    int32_t i = 0;
    size_t len = strlen(s);
    
    while (i < len) {        
        size_t num_bytes = 1;
        
        // UTF-8 два байта
        if (
                i + 1 < len
            && (s[i] & 0xe0) == 0xc0
            && (s[i + 1] & 0xc0) == 0x80
        ) {
            num_bytes = 2;
        }
        // UTF-8 три байта
        else if (
                i + 2 < len
             && (s[i] & 0xf0) == 0xe0
             && (s[i + 1] & 0xc0) == 0x80
             && (s[i + 2] & 0xc0) == 0x80
        ) {
            i += 2;
            num_bytes = 3;
        }
        // UTF-8 четыре байта
        else if (
                i + 3 < len
             && (s[i] & 0xf8) == 0xf0
             && (s[i + 1] & 0xc0) == 0x80
             && (s[i + 2] & 0xc0) == 0x80
             && (s[i + 3] & 0xc0) == 0x80
        ) {
            i += 3;
            num_bytes = 4;
        }
        
        if (num_bytes) {
            i += num_bytes;
        } else {
            return false;
        }
    }
    
    return true;
}
//------------------------------------------------------------------------------
uint32_t *ustr_Utf8_To_Utf32(const char* text) {
    size_t utf8Len   = ustr_Utf8Len(text);
    uint32_t *result = malloc(sizeof(uint32_t) * (utf8Len + 1));

    size_t ztUtf8 = 0;
    size_t ztUtf32 = 0;
    while (text[ztUtf8] != 0) {
        if ((text[ztUtf8] & 0x80) == 0) {
            // 1 byte code point, ASCII
            result[ztUtf32] = (text[ztUtf8] & 0x7F);
            ztUtf8 += 1;
        }
        else if ((text[ztUtf8] & 0xE0) == 0xC0) {
            // 2 byte code point
            result[ztUtf32] = (text[ztUtf8] & 0x1F) << 6 | (text[ztUtf8 + 1] & 0x3F);
            if (result[ztUtf32] < 0x80u)				// Not a valid result, Wrong encoding
                result[ztUtf32] = 0;				// Out of UTF8 bound, skip data  
            else if (result[ztUtf32] > 0x7ffu)		// Not a valid result, Wrong encoding
                result[ztUtf32] = 0;				// Out of UTF8 bound, skip data 
            ztUtf8 += 2;
        }
        else if ((text[ztUtf8] & 0xF0) == 0xE0) {
            // 3 byte code point
            result[ztUtf32] = (text[ztUtf8] & 0xF) << 12 | (text[ztUtf8 + 1] & 0x3F) << 6 | (text[ztUtf8 + 2] & 0x3F);
            if (result[ztUtf32] < 0x800u)			// Not a valid result, Wrong encoding
                result[ztUtf32] = 0;				// Out of UTF8 bound, skip data  
            else if (result[ztUtf32] > 0xffffu)		// Not a valid result, Wrong encoding
                result[ztUtf32] = 0;				// Out of UTF8 bound, skip data  
            ztUtf8 += 3;
        }
        else {
            // 4 byte code point
            if (text[ztUtf8] <= 0xf4u)				// RFC3629 UTF8 do not allow larger values
                result[ztUtf32] = (text[ztUtf8] & 0x7) << 18 | (text[ztUtf8 + 1] & 0x3F) << 12 | (text[ztUtf8 + 2] & 0x3F) << 6 | (text[ztUtf8 + 3] & 0x3F);
            else									// Not a valid result, Wrong encoding
                result[ztUtf32] = 0;				// Out of UTF8 bound, skip data 
            if (result[ztUtf32] < 0x10000u)			// Not a valid result, Wrong encoding
                result[ztUtf32] = 0;				// Out of UTF8 bound, skip data  
            else if (result[ztUtf32] > 0x10FFFFu)	// Not a valid result, Wrong encoding 
                result[ztUtf32] = 0;				// Out of UTF8 bound, skip data  
            ztUtf8 += 4;
        }
        if (result[ztUtf32]) { // Only step when valid data
            ztUtf32++;
        }
    }
    
    result[utf8Len] = 0;
    return result;
}
//------------------------------------------------------------------------------
uint32_t *ustr_Utf8_To_Utf32_v2(const char* text, size_t *lenUtf8) {
    size_t utf8Len   = ustr_Utf8Len(text);
    uint32_t *result = malloc(sizeof(uint32_t) * (utf8Len + 1));

    size_t ztUtf8 = 0;
    size_t ztUtf32 = 0;
    
    *lenUtf8 = utf8Len;
    
    while (text[ztUtf8] != 0) {
        if ((text[ztUtf8] & 0x80) == 0) {
            // 1 byte code point, ASCII
            result[ztUtf32] = (text[ztUtf8] & 0x7F);
            ztUtf8 += 1;
        }
        else if ((text[ztUtf8] & 0xE0) == 0xC0) {
            // 2 byte code point
            result[ztUtf32] = (text[ztUtf8] & 0x1F) << 6 | (text[ztUtf8 + 1] & 0x3F);
            if (result[ztUtf32] < 0x80u)				// Not a valid result, Wrong encoding
                result[ztUtf32] = 0;				// Out of UTF8 bound, skip data  
            else if (result[ztUtf32] > 0x7ffu)		// Not a valid result, Wrong encoding
                result[ztUtf32] = 0;				// Out of UTF8 bound, skip data 
            ztUtf8 += 2;
        }
        else if ((text[ztUtf8] & 0xF0) == 0xE0) {
            // 3 byte code point
            result[ztUtf32] = (text[ztUtf8] & 0xF) << 12 | (text[ztUtf8 + 1] & 0x3F) << 6 | (text[ztUtf8 + 2] & 0x3F);
            if (result[ztUtf32] < 0x800u)			// Not a valid result, Wrong encoding
                result[ztUtf32] = 0;				// Out of UTF8 bound, skip data  
            else if (result[ztUtf32] > 0xffffu)		// Not a valid result, Wrong encoding
                result[ztUtf32] = 0;				// Out of UTF8 bound, skip data  
            ztUtf8 += 3;
        }
        else {
            // 4 byte code point
            if (text[ztUtf8] <= 0xf4u)				// RFC3629 UTF8 do not allow larger values
                result[ztUtf32] = (text[ztUtf8] & 0x7) << 18 | (text[ztUtf8 + 1] & 0x3F) << 12 | (text[ztUtf8 + 2] & 0x3F) << 6 | (text[ztUtf8 + 3] & 0x3F);
            else									// Not a valid result, Wrong encoding
                result[ztUtf32] = 0;				// Out of UTF8 bound, skip data 
            if (result[ztUtf32] < 0x10000u)			// Not a valid result, Wrong encoding
                result[ztUtf32] = 0;				// Out of UTF8 bound, skip data  
            else if (result[ztUtf32] > 0x10FFFFu)	// Not a valid result, Wrong encoding 
                result[ztUtf32] = 0;				// Out of UTF8 bound, skip data  
            ztUtf8 += 4;
        }
        if (result[ztUtf32]) { // Only step when valid data
            ztUtf32++;
        }
    }
    
    result[utf8Len] = 0;
    return result;
}
//------------------------------------------------------------------------------
char *ustr_Utf32_To_Utf8(const uint32_t* text) {
    size_t lenText = ustr_StrLenUtf32(text);
    char *result = malloc(ustr_StrLenUtf32AsUtf8(text) + 1);
    size_t i = 0, j = 0;
    
    for (; j < lenText; j++) {
        if (text[j] <= 0x7Fu) {
            result[i++] = (char)text[j];
        }
        else if (text[j] <= 0x7FFu) {
            result[i++] = (char)(0xC0u | (text[j] >> 6));				/* 110xxxxx */
            result[i++] = (char)(0x80u | (text[j] & 0x3Fu));			/* 10xxxxxx */
        }
        else if (text[j] <= 0xFFFFu) {
            result[i++] = (char)(0xE0u | (text[j] >> 12));			/* 1110xxxx */
            result[i++] = (char)(0x80u | ((text[j] >> 6) & 0x3Fu));	/* 10xxxxxx */
            result[i++] = (char)(0x80u | (text[j] & 0x3Fu));			/* 10xxxxxx */
        }
        else if (text[j] <= 0x10FFFFu) {
            result[i++] = (char)(0xF0u | (text[j] >> 18));			/* 11110xxx */
            result[i++] = (char)(0x80u | ((text[j] >> 12) & 0x3Fu));	/* 10xxxxxx */
            result[i++] = (char)(0x80u | ((text[j] >> 6) & 0x3Fu));	/* 10xxxxxx */
            result[i++] = (char)(0x80u | (text[j] & 0x3Fu));			/* 10xxxxxx */
        }
    }
    
    result[i] = '\0';
    return result;
}
//------------------------------------------------------------------------------
char *ustr_Utf32_To_Utf8_2(const uint32_t* text, uint32_t limit) {
    size_t lenText = ustr_StrLenUtf32(text);
    char *result = malloc(ustr_StrLenUtf32AsUtf8_2(text, limit) + 1);
    size_t i = 0, j = 0;
    
    for (; j < lenText; j++) {
        if (j >= limit) {
            break;
        }
        
        if (text[j] <= 0x7Fu) {
            result[i++] = (char)text[j];
        }
        else if (text[j] <= 0x7FFu) {
            result[i++] = (char)(0xC0u | (text[j] >> 6));				/* 110xxxxx */
            result[i++] = (char)(0x80u | (text[j] & 0x3Fu));			/* 10xxxxxx */
        }
        else if (text[j] <= 0xFFFFu) {
            result[i++] = (char)(0xE0u | (text[j] >> 12));			/* 1110xxxx */
            result[i++] = (char)(0x80u | ((text[j] >> 6) & 0x3Fu));	/* 10xxxxxx */
            result[i++] = (char)(0x80u | (text[j] & 0x3Fu));			/* 10xxxxxx */
        }
        else if (text[j] <= 0x10FFFFu) {
            result[i++] = (char)(0xF0u | (text[j] >> 18));			/* 11110xxx */
            result[i++] = (char)(0x80u | ((text[j] >> 12) & 0x3Fu));	/* 10xxxxxx */
            result[i++] = (char)(0x80u | ((text[j] >> 6) & 0x3Fu));	/* 10xxxxxx */
            result[i++] = (char)(0x80u | (text[j] & 0x3Fu));			/* 10xxxxxx */
        }
    }
    
    result[i] = '\0';
    return result;
}
//------------------------------------------------------------------------------
char *ustr_charUtf32_To_Utf8(const uint32_t charConvert) {
    char *result = NULL;
    
    if (charConvert <= 0x7Fu) {
        result = malloc(1 + 1);
        result[0] = (char) charConvert;
        result[1] = '\0';
    }
    else if (charConvert <= 0x7FFu) {
        result = malloc(2 + 1);
        result[0] = (char)(0xC0u | (charConvert >> 6));                 /* 110xxxxx */
        result[1] = (char)(0x80u | (charConvert & 0x3Fu));              /* 10xxxxxx */
        result[2] = '\0';
    }
    else if (charConvert <= 0xFFFFu) {
        result = malloc(3 + 1);
        result[0] = (char)(0xE0u | (charConvert >> 12));		/* 1110xxxx */
        result[1] = (char)(0x80u | ((charConvert >> 6) & 0x3Fu));       /* 10xxxxxx */
        result[2] = (char)(0x80u | (charConvert & 0x3Fu));		/* 10xxxxxx */
        result[3] = '\0';
    }
    else if (charConvert <= 0x10FFFFu) {
        result = malloc(4 + 1);
        result[0] = (char)(0xF0u | (charConvert >> 18));		/* 11110xxx */
        result[1] = (char)(0x80u | ((charConvert >> 12) & 0x3Fu));	/* 10xxxxxx */
        result[2] = (char)(0x80u | ((charConvert >> 6) & 0x3Fu));	/* 10xxxxxx */
        result[3] = (char)(0x80u | (charConvert & 0x3Fu));		/* 10xxxxxx */
        result[4] = '\0';
    }
    
    return result;
}
//------------------------------------------------------------------------------
size_t ustr_StrLenUtf32(const uint32_t* str)
{
    uint32_t* s;
    for (s = (uint32_t*) str; *s; ++s);
    return(s - str);
}
//------------------------------------------------------------------------------
size_t ustr_StrLenUtf32AsUtf8(const uint32_t* textUtf32)
{
    size_t i = 0;
    size_t numCharsUtf8 = 0;
    while (textUtf32[i] != 0) {
        if (textUtf32[i] >= 0x10000u) {
            numCharsUtf8 += 3;
        }
        else if (textUtf32[i] >= 0x800u) {
            numCharsUtf8 += 2;
        }
        else if (textUtf32[i] >= 0x80u) {
            numCharsUtf8 += 1;
        }
        numCharsUtf8++;
        i++;
    }
    return numCharsUtf8;
}
//------------------------------------------------------------------------------
size_t ustr_StrLenUtf32AsUtf8_2(const uint32_t* textUtf32, uint32_t limit)
{
    size_t i = 0;
    size_t numCharsUtf8 = 0;
    while (textUtf32[i] != 0) {
        if (i >= limit) {
            break;
        }
        
        if (textUtf32[i] >= 0x10000u) {
            numCharsUtf8 += 3;
        }
        else if (textUtf32[i] >= 0x800u) {
            numCharsUtf8 += 2;
        }
        else if (textUtf32[i] >= 0x80u) {
            numCharsUtf8 += 1;
        }
        numCharsUtf8++;
        i++;
    }
    return numCharsUtf8;
}
//------------------------------------------------------------------------------
uint32_t *ustr_Utf32StrSubstr(const uint32_t *string, int position, int length)
{
    if (string == NULL) {
        return NULL;
    }
    
    uint32_t *p = (uint32_t *) g_Mallocf((length + 1)* 4);

    memmove(      p
                , &(string[position])
                , length * 4);
    
    p[length] = 0;
    return p;
}
//------------------------------------------------------------------------------
char *ustr_Str32_SubStr8(const char* text, int32_t start_posIN32, int32_t end_posIN32)
{
    uint32_t utf8LenText = ustr_Utf8Len(text);
    uint32_t lenText = strlen(text);
    size_t i = 0, index32 = 0, startPos = 0, endPos = 0;
    char *result = NULL;
    
    if (start_posIN32 > 0) {
        for (; i < lenText;) {
            if (start_posIN32 == index32) {
                startPos = i;
                break;
            }
            
            if (0xf0 == (0xf8 & text[i])) /* 4-byte */ {
                i += 4;
            }
            else if (0xe0 == (0xf0 & text[i])) /* 3-byte */ {
                i += 3;
            }
            else if (0xc0 == (0xe0 & text[i])) /* 2-byte */ {
                i += 2;
            }
            else /* 1-byte */ {
                i += 1;
            }

            index32++;
        }
    }
    
    if (end_posIN32 < 0) {
        if (utf8LenText + end_posIN32 > 0) {
            index32 = 0;
            i = 0;

            for (; i < lenText;) {
                if (index32 == utf8LenText + end_posIN32) {
                    if (0xf0 == (0xf8 & text[i])) /* 4-byte */ {
                        endPos = i + 3;
                    }
                    else if (0xe0 == (0xf0 & text[i])) /* 3-byte */ {
                        endPos = i + 2;
                    }
                    else if (0xc0 == (0xe0 & text[i])) /* 2-byte */ {
                        endPos = i + 1;
                    }
                    
                    break;
                }

                if (0xf0 == (0xf8 & text[i])) /* 4-byte */ {
                    i += 4;
                }
                else if (0xe0 == (0xf0 & text[i])) /* 3-byte */ {
                    i += 3;
                }
                else if (0xc0 == (0xe0 & text[i])) /* 2-byte */ {
                    i += 2;
                }
                else /* 1-byte */ {
                    i += 1;
                }

                index32++;
            }
        }
    }
    else {
        if (end_posIN32 > utf8LenText - 1) {
            endPos = lenText - 1;
        }
        else if (end_posIN32 > start_posIN32) {
            index32 = 0;
            i = 0;
            
            for (; i < lenText;) {
                if (index32 == end_posIN32) {
                    if (0xf0 == (0xf8 & text[i])) /* 4-byte */ {
                        endPos = i + 3;
                    }
                    else if (0xe0 == (0xf0 & text[i])) /* 3-byte */ {
                        endPos = i + 2;
                    }
                    else if (0xc0 == (0xe0 & text[i])) /* 2-byte */ {
                        endPos = i + 1;
                    }
                    
                    break;
                }

                if (0xf0 == (0xf8 & text[i])) /* 4-byte */ {
                    i += 4;
                }
                else if (0xe0 == (0xf0 & text[i])) /* 3-byte */ {
                    i += 3;
                }
                else if (0xc0 == (0xe0 & text[i])) /* 2-byte */ {
                    i += 2;
                }
                else /* 1-byte */ {
                    i += 1;
                }

                index32++;
            }
        }
    }
    
    //printf("startPos: %ld, endPos: %ld", startPos, endPos);
    
    if (endPos == 0) {
        result    = malloc(1);
        result[0] = '\0';
    }
    else {
        result    = malloc(endPos - startPos + 1 + 1);
        memcpy(result, text + startPos, endPos - startPos + 1);
        result[endPos - startPos + 1] = '\0';
    }
    
    return result;
}
//------------------------------------------------------------------------------
char *ustr_Str32_GetCharStr8(const char* text, uint32_t pos)
{
    uint32_t utf8LenText = ustr_Utf8Len(text);
    uint32_t lenText = strlen(text);
    size_t i = 0, index32 = 0;
    
    if (pos > utf8LenText - 1) {
        return NULL;
    }
    
    for (; i < lenText;) {
        
        if (0xf0 == (0xf8 & text[i])) /* 4-byte */ {
            if (pos == index32) {
                char *result = malloc(5);
                result[0] = text[i];
                result[1] = text[i + 1];
                result[2] = text[i + 2];
                result[3] = text[i + 3];
                result[4] = '\0';
                
                return result;
            }
            
            i += 4;
        }
        else if (0xe0 == (0xf0 & text[i])) /* 3-byte */ {
            if (pos == index32) {
                char *result = malloc(4);
                result[0] = text[i];
                result[1] = text[i + 1];
                result[2] = text[i + 2];
                result[3] = '\0';
                
                return result;
            }
            
            i += 3;
        }
        else if (0xc0 == (0xe0 & text[i])) /* 2-byte */ {
            if (pos == index32) {
                char *result = malloc(3);
                result[0] = text[i];
                result[1] = text[i + 1];
                result[2] = '\0';
                
                return result;
            }
            
            i += 2;
        }
        else /* 1-byte */ {
            if (pos == index32) {
                char *result = malloc(2);
                result[0] = text[i];
                result[1] = '\0';
                
                return result;
            }
            
            i += 1;
        }
        
        index32++;
    }
    
    return NULL;
}
//------------------------------------------------------------------------------
bool ustr_Utf32_CmpICaseInFormatStr8(const char* v1, const char* v2)
{
    if (v1 == NULL || v2 == NULL) {
        return false;
    }
    
    size_t v1_len, v2_len;
    
    uint32_t *v1_str32 = ustr_Utf8_To_Utf32_v2(v1, &v1_len);
    uint32_t *v2_str32 = ustr_Utf8_To_Utf32_v2(v2, &v2_len);
    
    if (v1_len != v2_len) {
        free(v1_str32);
        free(v2_str32);
        return false;
    }
    
    for (size_t i = 0; i < v1_len; i++) {
        if (! ustr_testUtf32_UpperOrLowerCaseChar(v1_str32[i], v2_str32[i])) {
            free(v1_str32);
            free(v2_str32);
            return false;
        }
    }
    
    free(v1_str32);
    free(v2_str32);
    return true;
}
//------------------------------------------------------------------------------
bool ustr_Utf32_StartsWithIgnoreCaseInFormatStr8(const char* pre, const char* str)
{
    if (pre == NULL || str == NULL) {
        return false;
    }
    
    size_t pre_len, str_len;
    
    uint32_t *pre_str32 = ustr_Utf8_To_Utf32_v2(pre, &pre_len);
    uint32_t *str_str32 = ustr_Utf8_To_Utf32_v2(str, &str_len);
    
    if (str_len < pre_len) {
        free(pre_str32);
        free(str_str32);
        return false;
    }
    
    for (size_t i = 0; i < pre_len; i++) {
        if (! ustr_testUtf32_UpperOrLowerCaseChar(pre_str32[i], str_str32[i])) {
            free(pre_str32);
            free(str_str32);
            return false;
        }
    }
    
    free(pre_str32);
    free(str_str32);
    return true;
}
//------------------------------------------------------------------------------
bool ustr_Utf32_EndsWithIgnoreCaseInFormatStr8(const char* end, const char* str)
{
    if (end == NULL || str == NULL) {
        return false;
    }
    
    size_t end_len, str_len;
    
    uint32_t *end_str32 = ustr_Utf8_To_Utf32_v2(end, &end_len);
    uint32_t *str_str32 = ustr_Utf8_To_Utf32_v2(str, &str_len);
    
    if (str_len < end_len) {
        free(end_str32);
        free(str_str32);
        return false;
    }
    
    for (size_t i = 0; i < end_len; i++) {
        if (! ustr_testUtf32_UpperOrLowerCaseChar(end_str32[i], str_str32[str_len - end_len + i])) {
            free(end_str32);
            free(str_str32);
            return false;
        }
    }
    
    free(end_str32);
    free(str_str32);
    return true;
}
//------------------------------------------------------------------------------
bool ustr_Utf32_HaveIgnoreCaseInFormatStr8(const char* search, const char* str)
{
    if (search == NULL || str == NULL) {
        return false;
    }
    
    size_t search_len, str_len;
    
    uint32_t *search_str32 = ustr_Utf8_To_Utf32_v2(search, &search_len);
    uint32_t *str_str32    = ustr_Utf8_To_Utf32_v2(str, &str_len);
    
    if (str_len < search_len) {
        free(search_str32);
        free(str_str32);
        return false;
    }
    
    bool found = false;
    
    for (size_t i = 0, j; i < str_len - search_len + 1; i++) {
        found = true;
        
        for (j = 0; j < search_len; j++) {
            if (! ustr_testUtf32_UpperOrLowerCaseChar(search_str32[j], str_str32[i + j])) {
                found = false;
                break;
            }
        }
        
        if (found) {
            break;
        }
    }
    
    free(search_str32);
    free(str_str32);
    return found;
}
//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
/*
 https://unicode.org/Public/UNIDATA/UnicodeData.txt
 */
bool ustr_initMapperUtf(const char *fileName)
{
    if (fileName == NULL) {
        return false;
    }
    
    FILE *file = fopen(fileName, "r");
    if (file == NULL) {
        printf("Unable to open file: '%s'\n", fileName);
        return 1;
    }
    
    mapUtfCaseLower = mapU32U32_Create();
    mapUtfCaseUpper = mapU32U32_Create();
    
    char line[1024];
    uint16_t indexInLine, i = 0, startPos = 0;
    uint32_t codeFirst, codeSecond, totoalCountUpper = 0, totoalCountLower = 0;
    bool isCapital, isSmall;
    
    while (fgets(line, sizeof(line), file)) {
        if (!(
                strstr(line, "LETTER") != NULL
            ||  strstr(line, "NUMERAL") != NULL
        )) {
            continue;
        }
        
        line[strcspn(line, "\n")] = 0;   // Remove trailing newline
        isCapital   = false;
        isSmall     = false;
        codeFirst   = 0;
        codeSecond  = 0;
        
        for (i = 0, indexInLine = 0, startPos = 0; line[i]; i++) {
            if (line[i] == ';') {
                if (indexInLine == 0) {
                    codeFirst = (uint32_t) strtol(line + startPos, NULL, 16);
                }
                else if (indexInLine == 1) {
                    if (strstr(line + startPos, "SMALL") != NULL) {
                        isSmall = true;
                    }
                    else if (strstr(line + startPos, "CAPITAL") != NULL) {
                        isCapital = true;
                    }
                }
                else if (isCapital && indexInLine == 13) {
                    codeSecond = (uint32_t) strtol(line + startPos, NULL, 16);
                }
                
                startPos = i + 1;
                indexInLine++;
            }
        }
        
        if (isSmall) {
            codeSecond = (uint32_t) strtol(line + startPos, NULL, 16);
        }
        
        if (
                codeFirst != 0
            &&  codeSecond != 0
            &&  (isSmall || isCapital)
        ) {
            if (isCapital) {
                mapU32U32_Set(mapUtfCaseUpper, codeFirst, codeSecond);
                totoalCountUpper++;
            }
            else {
                mapU32U32_Set(mapUtfCaseLower, codeFirst, codeSecond);
                totoalCountLower++;
            }
        }
    }
    
    //printf("totoalCountLower: %u\n", totoalCountLower);
    //printf("totoalCountUpper: %u\n", totoalCountUpper);
    
    //mapU32_DebugPrint(mapUtfCaseLower);

    fclose(file);
    return false;
}
//------------------------------------------------------------------------------
void ustr_freeMapperUtf()
{
    mapU32U32_Destroy(mapUtfCaseUpper);
    mapU32U32_Destroy(mapUtfCaseLower);
}
//------------------------------------------------------------------------------
bool ustr_testUtf32_UpperOrLowerCaseChar(uint32_t charUint32_1, uint32_t charUint32_2)
{
    if (mapUtfCaseUpper == NULL || mapUtfCaseLower == NULL) {
        return false;
    }
    
    if (charUint32_1 == charUint32_2) {
        return true;
    }
    
    uint32_t value_1, value_2, value_3, value_4;
    bool found_1 = mapU32U32_GetValue(mapUtfCaseUpper, charUint32_1, &value_1);
    bool found_2 = mapU32U32_GetValue(mapUtfCaseLower, charUint32_2, &value_2);
    
    bool found_3 = mapU32U32_GetValue(mapUtfCaseUpper, charUint32_2, &value_3);
    bool found_4 = mapU32U32_GetValue(mapUtfCaseLower, charUint32_1, &value_4);
    
    if (
           (found_1 && value_1 == charUint32_2)
        || (found_2 && value_2 == charUint32_1)
        || (found_3 && value_3 == charUint32_1)
        || (found_4 && value_4 == charUint32_2)
    ) {
        return true;
    }
    
    return false;
}

//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
char *ustr_RandString(uint16_t length)
{
    if (length == 0) {
        return  NULL;
    }
    
    static char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789,.-#'?!";
    char *randomString = g_Mallocf(length +1);
        
    for (int n = 0;n < length;n++) {
        randomString[n] = charset[ rand() % 69 ];
    }

    randomString[length] = '\0';
    return randomString;
}
//------------------------------------------------------------------------------
char *ustr_RandStringAZ(uint16_t length)
{
    if (length == 0) {
        return  NULL;
    }
    
    static char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
    char *randomString = g_Mallocf(length +1);
        
    for (int n = 0;n < length;n++) {
        randomString[n] = charset[ rand() % 52 ];
    }

    randomString[length] = '\0';
    return randomString;
}
//------------------------------------------------------------------------------
char *ustr_RandStringAZ_Digit(uint16_t length)
{
    if (length == 0) {
        return  NULL;
    }
    
    static char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    char *randomString = g_Mallocf(length +1);
        
    for (int n = 0;n < length;n++) {
        randomString[n] = charset[ rand() % 62 ];
    }

    randomString[length] = '\0';
    return randomString;
}
//------------------------------------------------------------------------------
char *ustr_RandStringDigit(uint16_t length)
{
    if (length == 0) {
        return  NULL;
    }
    
    static char charset[] = "0123456789";
    char *randomString = g_Mallocf(length +1);
        
    for (int n = 0;n < length;n++) {
        randomString[n] = charset[ rand() % 10 ];
    }

    randomString[length] = '\0';
    return randomString;
}
//------------------------------------------------------------------------------
bool ustr_StartsWith(const char *pre, const char *str)
{
    /*size_t lenPre = strlen(pre),
           lenStr = strlen(str);
    return lenStr < lenPre ? false : memcmp(pre, str, lenPre) == 0;*/
    
    return strncmp(pre, str, strlen(pre)) == 0;
}
//------------------------------------------------------------------------------
bool ustr_EndWith(const char *end, const char *str)
{
    size_t lenEnd = strlen(end),
           lenStr = strlen(str);
    return lenStr < lenEnd ? false : memcmp(end, str + lenStr - lenEnd, lenEnd) == 0;
}
//------------------------------------------------------------------------------
char *ustr_FromFmt(const char *fmt, ...)
{
    va_list ap, ap1;
    va_start(ap, fmt);
    va_copy(ap1, ap);
    
    int len = vsnprintf(NULL, 0, fmt, ap1);
    if (len < 0) {
        return NULL;
    }

    va_end(ap1);
    char *result = g_Mallocf(len + 1);

    if (vsnprintf(result, len + 1, fmt, ap) < 0) {
        free(result);
        result = NULL;
    }

    va_end(ap);
    return result;
}
//------------------------------------------------------------------------------
char *ustr_Insert(char *original, const char *insert, int position)
{
    int original_len = strlen(original);
    int insert_len   = strlen(insert);
    
    if (position > original_len) {
        return NULL;
    }
    
    int new_len   = original_len + insert_len;
    char *result  = g_Mallocf(new_len + 1);
    
    memcpy(result, original, position);
    memcpy(result + position, insert, insert_len);
    memcpy(result + position + insert_len, original + position, original_len - position);
    
    result[new_len] = '\0';
    return result;
}
//------------------------------------------------------------------------------
char *ustr_Utf8_Insert(char *original, const char *insert, int position)
{
    int original_len = strlen(original);
    int insert_len   = strlen(insert);
    
    if (position > ustr_Utf8Len(original)) {
        return NULL;
    }
    
    int new_len   = original_len + insert_len;
    char *result  = g_Mallocf(new_len + 1);
    
    int positionUtf8 = 0, index = 0;
    char ch;
    
    while (index < position) {
        ch = original[positionUtf8];
        
        if (0xf0 == (0xf8 & ch)) {
            /* 4-byte utf8 code point (began with 0b11110xxx) */
            positionUtf8 += 4;
        } else if (0xe0 == (0xf0 & ch)) {
            /* 3-byte utf8 code point (began with 0b1110xxxx) */
            positionUtf8 += 3;
        } else if (0xc0 == (0xe0 & ch)) {
            /* 2-byte utf8 code point (began with 0b110xxxxx) */
            positionUtf8 += 2;
        } else { /* if (0x00 == (0x80 & *s)) { */
            /* 1-byte ascii (began with 0b0xxxxxxx) */
            positionUtf8 += 1;
        }
        
        index++;
    }
    
    memcpy(result, original, positionUtf8);
    memcpy(result + positionUtf8, insert, insert_len);
    memcpy(result + positionUtf8 + insert_len, original + positionUtf8, original_len - positionUtf8);
    
    result[new_len] = '\0';
    return result;
}
//------------------------------------------------------------------------------
char *ustr_GetUuid()
{
    srand (clock());
    char *result = g_Mallocf(37);
    //char GUID[40] = "";
    int t = 0;
    char szTemp[] = "xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx";
    char szHex[]  = "0123456789ABCDEF-";
    int nLen      = 36; //strlen (szTemp);

    for (t=0; t < nLen + 1; t++) {
        int r = rand () % 16;
        //char c = ' ';

        switch (szTemp[t]) {
            case 'x' : { result[t] = szHex [r]; } break;
            case 'y' : { result[t] = szHex [r & 0x03 | 0x08]; } break;
            case '-' : { result[t] = '-'; } break;
            case '4' : { result[t] = '4'; } break;
        }

        //GUID[t] = ( t < nLen ) ? c : 0x00;
    }

    result[36] = '\0';
    return result;
}
//------------------------------------------------------------------------------
void ustr_RemoveChars(char *str, char garbage) {
    if (str == NULL) {
        return;
    }
    
    char *src, *dst;
    for (src = dst = str; *src != '\0'; src++) {
        *dst = *src;
        if (*dst != garbage) dst++;
    }
    *dst = '\0';
}
//------------------------------------------------------------------------------
bool ustr_ValidateEmail(const char *src)
{
    if (   src == NULL
        || strlen(src) < 6
    ) {
        return false;
    }
    
    char ch;
    uint32_t i, len = strlen(src), posS = 0;
    
    if ( len < 6 ) {
        return false;
    }
    
    for (i = 1; i < len - 1; i++) {
        if (src[i] == '@') {
            posS = i;
            break;
        }
    }
    
    if (posS == 0) {
        return false;
    }
    
    for (i = 0; i < posS; i++) {
        ch = src[i];
        
        if (! (
                   (ch >= 'a' && ch <= 'z')
                || (ch >= 'A' && ch <= 'Z')
                || (ch >= '0' && ch <= '9')
                || ch == '.'
                || ch == '-'
                || ch == '_'
              )
        ) {
            return false;
        }
        
        if (   i == 0
            && ( ch == '.' || ch == '_' || ch == '-' )
        ) {
            return false;
        }
    }
    
    if (len - (posS + 1) < 4) {
        return false;
    }
    
    for (i = posS + 1; i < len; i++) {
        ch = src[i];
        
        if (! (
                   (ch >= 'a' && ch <= 'z')
                || (ch >= 'A' && ch <= 'Z')
                || (ch >= '0' && ch <= '9')
                || ch == '.'
                || ch == '-'
                || ch == '_'
              )
        ) {
            return false;
        }
        
        if (   i == len - 1
            && ( ch == '.' || ch == '_' || ch == '-' )
        ) {
            return false;
        }
    }
    
    return true;
}
//------------------------------------------------------------------------------
char *ustr_StrArrayToStringWithSeparator(StrArray *strArray, char *separatorStr)
{
    if (    strArray == NULL
         || strArray->len == 0
         || separatorStr == NULL
         || strlen(separatorStr) == 0
    ) {
        return NULL;
    }
    
    StrBuf *strBuf = sbuf_Create();
    
    for (uint32_t i = 0; i < strArray->len; i++) {
        if (i > 0) {
            sbuf_AddStr(strBuf, separatorStr);
        }
        
        sbuf_AddStr(strBuf, strArray->list[i]);
    }
    
    char *result = sbuf_ToString(strBuf);
    sbuf_Destroy(strBuf);
    
    return result;
}
//------------------------------------------------------------------------------
char *ustr_ConvertSpecialChars(const char *src)
{
    StrBuf *buff  = sbuf_Create();
    uint32_t lenSrc = strlen(src);
    
    for (uint32_t i = 0; i < lenSrc; i++) {
        
        // UTF-8 два байта
        if (       i + 1 < lenSrc
                && (src[i] & 0xe0) == 0xc0
                && (src[i + 1] & 0xc0) == 0x80
        ) {
            i += 1;
            sbuf_AddChar(buff, src[i]);
            sbuf_AddChar(buff, src[i + 1]);
            continue;
        }
        // UTF-8 три байта
        else if (      i + 2 < lenSrc
                    && (src[i] & 0xf0) == 0xe0
                    && (src[i + 1] & 0xc0) == 0x80
                    && (src[i + 2] & 0xc0) == 0x80
        ) {
            i += 2;
            sbuf_AddChar(buff, src[i]);
            sbuf_AddChar(buff, src[i + 1]);
            sbuf_AddChar(buff, src[i + 2]);
            continue;
        }
        // UTF-8 четыре байта
        else if (      i + 3 < lenSrc
                    && (src[i] & 0xf8) == 0xf0
                    && (src[i + 1] & 0xc0) == 0x80
                    && (src[i + 2] & 0xc0) == 0x80
                    && (src[i + 3] & 0xc0) == 0x80
        ) {
            i += 3;
            sbuf_AddChar(buff, src[i]);
            sbuf_AddChar(buff, src[i + 1]);
            sbuf_AddChar(buff, src[i + 2]);
            sbuf_AddChar(buff, src[i + 3]);
            continue;
        }
        
        if (
                src[i] == '\\'
            &&  i + 1 < lenSrc
        ) {
            if (src[i + 1] == '\'') {
                sbuf_AddChar(buff, 0x27);  i++; continue;
            }
            else if (src[i + 1] == '\"') {
                sbuf_AddChar(buff, 0x22);  i++; continue;
            }
            else if (src[i + 1] == '?') {
                sbuf_AddChar(buff, 0x3f);  i++; continue;
            }
            else if (src[i + 1] == '\\') {
                sbuf_AddChar(buff, 0x5c);  i++; continue;
            }
            else if (src[i + 1] == 'a') {
                sbuf_AddChar(buff, 0x07);  i++; continue;
            }
            else if (src[i + 1] == 'b') {
                sbuf_AddChar(buff, 0x08);  i++; continue;
            }
            else if (src[i + 1] == 'f') {
                sbuf_AddChar(buff, 0x0c);  i++; continue;
            }
            else if (src[i + 1] == 'n') {
                sbuf_AddChar(buff, 0x0a);  i++; continue;
            }
            else if (src[i + 1] == 'r') {
                sbuf_AddChar(buff, 0x0d);  i++; continue;
            }
            else if (src[i + 1] == 't') {
                sbuf_AddChar(buff, 0x09);  i++; continue;
            }
            else if (src[i + 1] == 'v') {
                sbuf_AddChar(buff, 0x0b);  i++; continue;
            }
        }
        
        sbuf_AddChar(buff, src[i]);
    }
    
    char *result = sbuf_ToString(buff);
    sbuf_Destroy(buff);
    return result;
}
//------------------------------------------------------------------------------
bool ustr_HaveOnlyDigis(const char *src)
{
    if (src == NULL) {
        return false;
    }
    
    for (int i = 0, len = strlen(src); i < len; i++) {
        if (! isdigit( src[i] )) {
            return false;
        }
    }
    
    return true;
}
//------------------------------------------------------------------------------
int32_t ustr_StrPos(char *src, int lenHaystack, const char *needle, int startPos)
{
    int len_needle   = strlen(needle);
    int len_haystack = lenHaystack;
    
    if (     src == NULL
          || needle == NULL
          || len_needle > len_haystack
          || startPos > (len_haystack - 1)
    ) {
        return -1;
    }
    
    bool found = false;

    for(uint32_t i = startPos, j = 0; i < len_haystack; i++) {
        found = true;
        
        for (j = 0; j < len_needle; j++) {
            if (src[ i + j ] != needle[ j ]) {
                found = false;
                break;
            }
        }
        
        if (found) {
            return i;
        }
    }
    
    return -1;
}
//------------------------------------------------------------------------------