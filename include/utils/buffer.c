#include "buffer.h"

#define BUFFER_START_SIZE 64

void buf_Extend(Buffer* b, int len)
{
    if (b == NULL) {
        return;
    }
    
    if (b->len + len > b->size) {
        b->size *= 2;
        
        while (b->len + len > b->size) {
            b->size *= 2;
        }
        b->ptr = g_Reallocf(b->ptr, b->size);
    }
}

void buf_Clean(Buffer* b)
{
    if (b == NULL) {
        return;
    }
    
    b->len = 0;
}

void buf_RemoveFirst(Buffer* b, uint32_t startPos)
{
    if (b == NULL || b->len < startPos) {
        return;
    }
    
    memcpy(b->ptr, b->ptr + startPos, b->len - startPos);
    b->len -= startPos;
}

Buffer *buf_Create()
{
    Buffer* b = g_Mallocf(sizeof(Buffer));
    b->len  = 0;
    b->size = BUFFER_START_SIZE;
    b->ptr  = g_Mallocf(BUFFER_START_SIZE);

    return b;
}

Buffer *buf_CreateFromSrc(uint8_t *ptr, uint32_t len)
{
    Buffer* b = g_Mallocf(sizeof(Buffer));
    b->len  = len;
    b->size = len;
    b->ptr  = ptr;

    return b;
}

void buf_Destroy(Buffer *b)
{
    if(b == NULL) {
        return;
    }
    
    free(b->ptr);
    free(b);
}

void buf_AddData(Buffer *b, void *data, uint32_t len)
{
    if(b == NULL || data == NULL) {
        return;
    }
    
    buf_Extend(b, len);
    
    memcpy(b->ptr + b->len, data, len);
    b->len += len;
}

void buf_AddData_2(Buffer *b, Buffer *src)
{
    if(b == NULL || src == NULL || src->len == 0) {
        return;
    }
    
    buf_Extend(b, src->len);
    
    memcpy(b->ptr + b->len, src->ptr, src->len);
    b->len += src->len;
}

void buf_AddU8(Buffer* b, uint8_t data)
{
    if(b == NULL) {
        return;
    }
    
    buf_Extend(b, 1);
    
    b->ptr[b->len] = data;
    b->len += 1;
}

void buf_AddU16(Buffer* b, uint16_t data)
{
    if(b == NULL) {
        return;
    }
    
    buf_Extend(b, 2);
    
    b->ptr[b->len]   = (data >> 8) & 0xFF;
    b->ptr[b->len + 1] = data & 0xFF;

    b->len += 2;
}

void buf_AddU32(Buffer* b, uint32_t data)
{
    if(b == NULL) {
        return;
    }
    
    buf_Extend(b, 4);
    
    b->ptr[b->len]   = (data >> 24) & 0xFF;
    b->ptr[b->len+1] = (data >> 16) & 0xFF;
    b->ptr[b->len+2] = (data >> 8) & 0xFF;
    b->ptr[b->len+3] = data & 0xFF;

    b->len += 4;
}