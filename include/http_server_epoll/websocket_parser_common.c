#include "websocket_parser_common.h"


WebSocket_Parse *webSocket_Parse_Create()
{
    WebSocket_Parse *result     = g_Mallocf( sizeof(WebSocket_Parse) );
    result->isFinalFrame        = false;
    result->type                = WEBSOCKET_FRAME_TYPE__CLOSE_FRAME;
    result->frameNotFullLoaded  = false;
    result->payloadLength      = 0;
    result->payload             = NULL;
    result->endPos              = 0;
    return result;
}

void webSocket_Parse_Destroy(WebSocket_Parse *wp)
{
    free(wp);
}

WebSocket *webSocket_Create(const char *key)
{
    WebSocket *result = g_Mallocf( sizeof(WebSocket) );
    result->key   = ustr_StrNew(key);
    result->data  = buf_Create();
    return result;
}

void webSocket_Destroy(WebSocket *w)
{
    if (w == NULL) {
        return;
    }
    
    buf_Destroy(w->data);
    free(w->key);
    free(w);
}