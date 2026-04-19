#ifndef _BUF_H_
#define _BUF_H_

#include <stdint.h>
#include <string.h>
#include "../global.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint8_t* ptr;
    uint32_t len, size;
} Buffer;

Buffer *buf_Create();
Buffer *buf_CreateFromSrc(uint8_t *ptr, uint32_t len);
void    buf_Destroy(Buffer *b);
void    buf_AddData(Buffer *b, void *data, uint32_t len);
void    buf_AddData_2(Buffer *b, Buffer *src);
void    buf_AddU8(Buffer* b, uint8_t data);
void    buf_AddU16(Buffer* b, uint16_t data);
void    buf_AddU32(Buffer* b, uint32_t data);
void    buf_Extend(Buffer* b, int len);
void    buf_Clean(Buffer* b);
void    buf_RemoveFirst(Buffer* b, uint32_t startPos);
/*void    buf_AddU8(Buffer* b, uint8_t data);
void    buf_AddU16(Buffer* b, uint16_t data);
void    buf_AddU32(Buffer* b, uint32_t data);*/

#ifdef __cplusplus
}
#endif

#endif

