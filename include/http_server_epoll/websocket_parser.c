#include "websocket_parser.h"
#include <openssl/sha.h>
#include "../crypt/base64.h"

#define WEBSOCKET_HASHVALUE   "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"

StrBuf *webSocket_CreateAnswerHandshake(const char *key)
{
    if (key == NULL) {
        return NULL;
    }
    
    uint8_t lenKey = strlen(key);
    unsigned char digest[20] = {0}; // 160 bit sha1 digest
    
    printf("len: %ld\n", lenKey + strlen(WEBSOCKET_HASHVALUE) + 1);
    
    char *pre_key = g_Mallocf(lenKey + strlen(WEBSOCKET_HASHVALUE) + 1);
    snprintf(pre_key, lenKey + strlen(WEBSOCKET_HASHVALUE) + 1, "%s%s", key, WEBSOCKET_HASHVALUE);
    
    pre_key[ lenKey + strlen(WEBSOCKET_HASHVALUE) ] = '\0';
    
    printf("[%zd] pre_key: %s\n", strlen(pre_key), pre_key);
    
    SHA1( (unsigned char *) pre_key, strlen(pre_key), digest);
    
    free(pre_key);
    printf("DIGEST:"); for(int i = 0; i< 20; i++) printf("%02x ", digest[i]); printf("\n");
    
    //printf("[%zd] digest: %s\n", strlen( (char *) digest), (char *) digest);
    
    size_t output_length = 0;
    char *accept_key = base64_Encode(digest, 20, &output_length);
    
    /*lws_b64_encode_string(    (const char *) digest
                            , 20
                            , (char *) accept_key
                            , 30);*/
    
    StrBuf *result = sbuf_Create();
    sbuf_AddStr(result, "HTTP/1.1 101 Switching Protocols\r\n");
    sbuf_AddStr(result, "Upgrade: websocket\r\n");
    sbuf_AddStr(result, "Connection: Upgrade\r\n");
    sbuf_AddByFmt(result, "Sec-WebSocket-Accept: %s\r\n\r\n", accept_key);
    
    free(accept_key);
    return result;
}

static uint64_t __f_uint64(uint8_t *value)
{
    uint64_t length = 0;

    for (int i = 0; i < 8; i++) {
        length = (length << 8) | value[i];
    }

    return length;
}

static uint16_t __f_uint16(uint8_t *value)
{
    uint16_t length = 0;

    for (int i = 0; i < 2; i++) {
        length = (length << 8) | value[i];
    }

    return length;
}

WebSocket_Parse *webSocket_ParseFrame(Buffer *buffer)
{
    if (buffer == NULL) {
        return NULL;
    }
    
    WebSocket_Parse *result = webSocket_Parse_Create();
    
    if (buffer->len < 3) {
        result->frameNotFullLoaded = true;
        return result;
    }
    
    unsigned char msg_opcode  = buffer->ptr[0] & 0x0F;
    unsigned char msg_fin     = (buffer->ptr[0] >> 7) & 0x01;
    unsigned char msg_masked  = (buffer->ptr[1] >> 7) & 0x01;
    
    switch (msg_opcode) {
        case 0x0: result->type = WEBSOCKET_FRAME_TYPE__CONTINUE_FRAME; break;
        case 0x1: result->type = WEBSOCKET_FRAME_TYPE__TEXT_FRAME; break;
        case 0x2: result->type = WEBSOCKET_FRAME_TYPE__BINARY_FRAME; break;
        case 0x8: result->type = WEBSOCKET_FRAME_TYPE__CLOSE_FRAME; break;
        case 0x9: result->type = WEBSOCKET_FRAME_TYPE__PING_FRAME; break;
        case 0xA: result->type = WEBSOCKET_FRAME_TYPE__PONG_FRAME; break;
    }

    if (msg_fin == 1) {
        result->isFinalFrame = true;
    }

    // message decoding
    
    uint64_t payload_length = 0;
    uint64_t pos = 2;
    uint64_t length_field = buffer->ptr[1] & (~0x80);
    uint64_t mask = 0;
    
    if (length_field < 125) {
        payload_length = length_field;
    } else if (length_field == 126) {
        payload_length = __f_uint16( &buffer->ptr[2] );
        pos += 2;
    } else if (length_field == 127) {
        payload_length = __f_uint64( &buffer->ptr[2] );
        pos += 8;
    } else {
        payload_length = length_field;
    }
    
    /*if(length_field <= 125) {
        payload_length = length_field;
    }
    else if(length_field == 126) { //msglen is 16bit!
        //payload_length = in_buffer[2] + (in_buffer[3]<<8);
        payload_length = (
                (buffer->ptr[2] << 8) | 
                (buffer->ptr[3])
        );
        pos += 2;
    }
    else if(length_field == 127) { //msglen is 64bit!
        payload_length = (
                (buffer->ptr[2] << 56) | 
                (buffer->ptr[3] << 48) | 
                (buffer->ptr[4] << 40) | 
                (buffer->ptr[5] << 32) | 
                (buffer->ptr[6] << 24) | 
                (buffer->ptr[7] << 16) | 
                (buffer->ptr[8] << 8) | 
                (buffer->ptr[9])
        ); 
        pos += 8;
    }*/
    
    result->payloadLength = payload_length;
    //printf("PAYLOAD_LEN: %lu\n", payload_length);
    
    if(buffer->len < payload_length + pos) {
        result->frameNotFullLoaded = true;
        return result;
    }

    if(msg_masked) {
        mask = *((uint32_t*) (buffer->ptr + pos));
        pos += 4;

        // unmask data:
        unsigned char* c = buffer->ptr + pos;
        for(uint32_t i = 0; i < payload_length; i++) {
            c[i] = c[i] ^ ((unsigned char*) (&mask))[i % 4];
        }
    }
    
    if(buffer->len < payload_length + pos) {
        result->frameNotFullLoaded = true;
        return result;
    }
    
    result->payload = buf_Create();
    buf_AddData(result->payload, (void*)(buffer->ptr + pos), payload_length);
    
    result->endPos = pos + payload_length;
    return result;
}

Buffer *webSocket_MakeFrame(uint8_t type, uint8_t *data, uint32_t sizeData, int options)
{
    if (data == NULL || sizeData == 0) {
        return NULL;
    }
    
    uint8_t end_byte;
    
    if ((options & WEBSOCKET_FRAME__FINAL_FRAME) == 0x0) {
        end_byte = 0x0;
    } else if (options & WEBSOCKET_FRAME__FINAL_FRAME) {
        end_byte = 0x80;
    } else {
        return NULL;
    }
    
    Buffer *result = buf_Create();
    buf_AddU8(result, end_byte | type);
    
    if(sizeData <= 125) {
        buf_AddU8(result, sizeData);
    }
    else if(sizeData <= 65535) {
        buf_AddU8(result, 126);
        
        buf_AddU16(result, sizeData);
    }
    else {
        // >2^16-1 (65535)
        buf_AddU8(result, 127);
        
        // write 8 bytes length (significant first)
        // since msg_length is int it can be no longer than 4 bytes = 2^32-1
        // padd zeroes for the first 4 bytes
        for(int i = 3; i >= 0; i--) {
            buf_AddU8(result, 0);
        }
        // write the actual 32bit msg_length in the next 4 bytes
        for(int i=3; i >= 0; i--) {
            buf_AddU8(result, ((sizeData >> 8 * i) & 0xFF) );
        }
    }
    
    buf_AddData(result, data, sizeData);
    return result;
}

void webSocket_DebugPrint(WebSocket_Parse *ws)
{
    if (ws == NULL) {
       return; 
    }
    
    printf("=====\nwebSocket debuf\n\ttype: \t");
    
    switch(ws->type)
    {
        case WEBSOCKET_FRAME_TYPE__CONTINUE_FRAME:         printf("CONTINUE_FRAME"); break;
        case WEBSOCKET_FRAME_TYPE__TEXT_FRAME:             printf("TEXT_FRAME"); break;
        case WEBSOCKET_FRAME_TYPE__BINARY_FRAME:           printf("BINARY_FRAME"); break;
        case WEBSOCKET_FRAME_TYPE__CLOSE_FRAME:            printf("CLOSE_FRAME"); break;
        case WEBSOCKET_FRAME_TYPE__PING_FRAME:             printf("PING_FRAME"); break;
        case WEBSOCKET_FRAME_TYPE__PONG_FRAME:             printf("PONG_FRAME"); break;
        default: printf("ERROR\n");
    }
    
    printf("\n\tis final        : %s", ws->isFinalFrame ? "yes" : "no");
    printf("\n\tnot full loaded : %s", ws->frameNotFullLoaded ? "yes" : "no");
    printf("\n\tpayload length  : %lu", ws->payloadLength);
    printf("\n\tend pos         : %lu", ws->endPos);
    printf("\n\tpayload len 1   : %lu", ws->payloadLength);
    printf("\n\tpayload len 2   : %u",  ws->payload->len);
    printf("\n=====\n");
    
    if (ws->type == WEBSOCKET_FRAME_TYPE__TEXT_FRAME) {
        char *ss = ustr_StrNew_2( (char *) ws->payload->ptr, ws->payload->len);
        
        printf("'%s'", ss);
        printf("\n=====\n");
        
        free(ss);
    }
}