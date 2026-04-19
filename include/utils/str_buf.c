#include "str_buf.h"

#define START_SIZE 16

//------------------------------------------------------------------------------
static void __extend(StrBuf *b, uint32_t len)
{
    if (b->len + len > b->size) {
        b->size *= 2;
        
        while (b->len + len > b->size) {
            b->size *= 2;
        }
        b->buf = (char*) g_Reallocf(b->buf, b->size);
    }
}
//------------------------------------------------------------------------------
StrBuf *sbuf_Create() 
{
    StrBuf *b = g_Mallocf(sizeof(StrBuf));
    b->len  = 0;
    b->size = START_SIZE;
    b->buf  = g_Mallocf(START_SIZE);
    
    b->buf[ b->len ] = '\0';
    return b;
}
//------------------------------------------------------------------------------
StrBuf *sbuf_Create_2(StrBuf *strBuf)
{
    if (strBuf == NULL) {
        return sbuf_Create();
    }
    
    StrBuf *b = g_Mallocf(sizeof(StrBuf));
    b->len  = strBuf->len;
    b->size = strBuf->len;
    b->buf  = g_Mallocf(strBuf->len + 1);
    
    memcpy(b->buf, strBuf->buf, strBuf->len);
    
    b->buf[ strBuf->len ] = '\0';
    return b;
}
//------------------------------------------------------------------------------
StrBuf *sbuf_Create_3(char *src)
{
    if (src == NULL) {
        return NULL;
    }
    
    StrBuf *b = g_Mallocf(sizeof(StrBuf));
    b->len  = strlen(src);
    b->size = b->len + 1; // for '\0'
    b->buf  = src;
    return b;
}
//------------------------------------------------------------------------------
StrBuf *sbuf_CreateFromStr(const char *str)
{
    StrBuf *b = g_Mallocf(sizeof(StrBuf));
    b->len  = 0;
    b->size = START_SIZE;
    b->buf  = g_Mallocf(START_SIZE);
    
    sbuf_AddStr(b, str);
    return b;
}
//------------------------------------------------------------------------------
void sbuf_Destroy(StrBuf *b)
{
    if (b == NULL) {
        return;
    }
    
    free(b->buf);
    free(b);
}
//------------------------------------------------------------------------------
void sbuf_Add(StrBuf *b, const char *data, uint32_t len) 
{
    if (b == NULL) {
        return;
    }
    
    __extend(b, len + 1);

    memcpy(b->buf + b->len, data, len);
    b->len += len;
    b->buf[ b->len ] = '\0';
}
//------------------------------------------------------------------------------
void sbuf_AddChar(StrBuf *b, const char ch) 
{
    if (b == NULL) {
        return;
    }
    
    __extend(b, 2);

    b->buf[ b->len ] = ch;
    b->len++;
    b->buf[ b->len ] = '\0';
}
//------------------------------------------------------------------------------
void sbuf_AddStr(StrBuf *b, const char *data) 
{
    if (b == NULL) {
        return;
    }
    
    int len = strlen(data);
    __extend(b, len + 1);

    memcpy(b->buf + b->len, data, len);
    b->len += len;
    b->buf[ b->len ] = '\0';
}
//------------------------------------------------------------------------------
void sbuf_AddByFmt(StrBuf *b, char *fmt, ...)
{
    if (b == NULL) {
        return;
    }
    
    char *buf;
    va_list args , argsc ;  //argsc is used in the second vsnprintf()
    int size;

    va_start(args, fmt);
    va_copy( argsc , args ) ; //make a copy of args
    size = vsnprintf(NULL, 0, fmt, args)  + 1;
    buf = malloc(size);
    vsnprintf(buf, size, fmt, argsc);  //use the copy since args is not valid
    
    sbuf_AddStr(b, buf);
    
    free(buf);
    va_end(args);
    va_end(argsc);  //destroy both
}
//------------------------------------------------------------------------------
void sbuf_Insert(StrBuf *b, const char *insert, int position)
{
    if (b == NULL) {
        return;
    }
    
    int original_len = b->len;
    int insert_len   = strlen(insert);
    
    if (position > original_len) {
        return;
    }
    
    int new_len   = original_len + insert_len;
    char *result  = g_Mallocf(new_len + 1);
    
    memcpy(result, b->buf, position);
    memcpy(result + position, insert, insert_len);
    memcpy(result + position + insert_len, b->buf + position, original_len - position);
    
    result[new_len] = '\0';
    
    b->len = new_len;
    b->size = new_len;
    free(b->buf);
    b->buf = result;
}
//------------------------------------------------------------------------------
void sbuf_InsertChar(StrBuf *b, const char ch, int position)
{
    if (b == NULL) {
        return;
    }
    
    int original_len = b->len;
    
    if (position > original_len) {
        return;
    }
    
    int new_len   = original_len + 1;
    char *result  = g_Mallocf(new_len + 1);
    
    memcpy(result, b->buf, position);
    memcpy(result + position, &ch, 1);
    memcpy(result + position + 1, b->buf + position, original_len - position);
    
    result[new_len] = '\0';
    
    b->len = new_len;
    b->size = new_len;
    free(b->buf);
    b->buf = result;
}
//------------------------------------------------------------------------------
void sbuf_Clean(StrBuf *b)
{
    if (b == NULL) {
        return;
    }
    
    b->buf[0] = '\0';
    b->len = 0;
}
//------------------------------------------------------------------------------
char *sbuf_SubStr(StrBuf *b, uint32_t position, uint32_t length)
{
    if (b == NULL) {
        return NULL;
    }
    
    char *p;
    
    /*if (length <= 0) {
        length = b->len - position;
    }*/
    
    p = (char *) g_Mallocf(length + 1);
    
    if (p == NULL) {
       printf("StrBuf_substr: Unable to allocate memory.\n");
       exit(1);
    }
    
    memmove(p, b->buf + position, length);
    p[length] = '\0';
    return p;
}
//------------------------------------------------------------------------------
void sbuf_Replace(StrBuf *b, uint32_t position, uint32_t length, const char *string) 
{
    if (b == NULL) {
        return;
    }
    
    uint32_t len_string, total_new_len, len_src_origin = b->len;
    
    len_string = strlen(string);
    total_new_len = (position + len_string + (len_src_origin - (position + length)) );
    
    __extend(b, total_new_len);
    
    memmove(b->buf + position + len_string, b->buf + position + length, (len_src_origin - (position + length)));
    memmove(b->buf + position, string, len_string);
    
    b->buf[total_new_len] = '\0';
    b->len = total_new_len;
}
//------------------------------------------------------------------------------
void sbuf_ReplaceAll(StrBuf *b, const char *string, uint32_t length, const char *new_string, uint32_t new_length)
{
    if (b == NULL) {
        return;
    }
    
    uint32_t i, j, found_count = 0;
    bool found;
    
    if (length == 0) {
        return;
    }
    
    for (i = 0; i < b->len; ++i) {
        if (b->buf[i] == string[0]) {
            found = true;
            
            for (j = 1; j < length; ++j) {
                if (b->buf[i + j] != string[j]) {
                    found = false;
                    break;
                }
            }
            
            if (found) {
                found_count++;
                i+= length - 1;
            } 
        }
    }
    
    //printf("found_count: %d\n", found_count);
    //printf("len: %d, new len: %d\n", b->len, b->len - found_count * length + found_count * new_length);
    
    __extend(b, b->len - found_count * length + found_count * new_length);
    
    for (i = 0; i < b->len; ++i) {
        if (b->buf[i] == string[0]) {
            found = true;
            
            for (j = 1; j < length; ++j) {
                if (b->buf[i + j] != string[j]) {
                    found = false;
                    break;
                }
            }
            
            if (found) {
                //printf("1) i: %d '%s' %d\n", i, b->buf, b->len);
                
                memmove(b->buf + i + new_length, b->buf + i + length, b->len - i - length);
                memcpy(b->buf + i, new_string, new_length);
                
                i += new_length - 1;
                
                b->len = b->len - length + new_length;
                b->buf[b->len] = '\0';
                //printf("2) i: %d '%s' %d\n", i, b->buf, b->len);
            } 
        }
    }
}
//------------------------------------------------------------------------------
void sbuf_Trim(StrBuf *b) 
{
    if (b == NULL) {
        return;
    }
    
    uint32_t start = 0, len = b->len, end = len - 1;

    // Remove leading whitespace
    while (isspace(b->buf[start])) {
        start++;
    }

    // Remove trailing whitespace
    while (end > start && isspace(b->buf[end])) {
        end--;
    }

    // If the string was trimmed, adjust the null terminator
    if (start > 0 || end < (len - 1)) {
        memmove(b->buf, b->buf + start, end - start + 1);
        b->buf[end - start + 1] = '\0';
        b->len = end - start + 1;
        return;
    }

    //b->len = len;
}
//------------------------------------------------------------------------------
void sbuf_RemoveChars(StrBuf *b, const char *sequence)
{
    if (b == NULL) {
        return;
    }
    
    char tmp[b->len];
    char *ptr = b->buf;
    uint32_t i, pos = 0, seqlen = strlen(sequence);
    
    if (seqlen == 0) {
        return;
    }

    while (*ptr != '\0') {
        for (i = 0; i < seqlen; ++i) {
            if (*ptr != sequence[i]) {
                tmp[pos++] = *ptr;
            }
        }
        ptr++;
    }

    tmp[pos] = '\0';
    
    b->len = pos;
    memcpy(b->buf, tmp, pos);
    b->buf[pos] = '\0';
}
//------------------------------------------------------------------------------
int32_t sbuf_FindFirst(StrBuf *b, const char *search_string, uint32_t search_length, uint32_t start_pos, bool *foundResult) 
{
    if (b == NULL) {
        return -1;
    }
    
    uint32_t i, j;
    uint8_t found;
    
    if (search_length == 0 || foundResult == NULL) {
        return -1;
    }
    
    *foundResult = false;
    
    for (i = start_pos; i < b->len; ++i) {
        if (b->buf[i] == search_string[0]) {
            found = 1;
            
            for (j = 1; j < search_length; ++j) {
                if (b->buf[i + j] != search_string[j]) {
                    found = 0;
                    break;
                }
            }
            
            if (found == 1) {
                *foundResult = true;
                return i;
            } 
        }
    }
    
    return -1;
}
//------------------------------------------------------------------------------
char *sbuf_ToString(StrBuf *b)
{
    if (b == NULL) {
        return NULL;
    }
    
    char *result = g_Mallocf(b->len + 1);
    memcpy(result, b->buf, b->len);
    result[ b->len ] = '\0';
    
    return result;
}
//------------------------------------------------------------------------------
void sbuf_DebugPrint(StrBuf *b)
{
    if (b == NULL) {
        return;
    }
    
    printf("StrBuf len: %u, size: %u, buf:'%s'\n", b->len, b->size, b->buf);
}
//------------------------------------------------------------------------------