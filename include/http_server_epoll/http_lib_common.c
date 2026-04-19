#include "http_lib_common.h"

HttpParser_Multipart *httpParser_HttpParser_Multipart_Create(MapSR *headers, Buffer *data)
{
    HttpParser_Multipart *result  = g_Mallocf( sizeof(HttpParser_Multipart) );
    result->headers  = headers;
    result->data     = data;
    return result;
}

void httpParser_HttpParser_Multipart_Destroy(HttpParser_Multipart *v)
{
    if (v == NULL) {
        return;
    }
    
    mapStrRef_Destroy(v->headers);
    buf_Destroy(v->data);
    free(v);
}

HttpParser_HeaderValueList_Item *httpParser_HeaderValueList_Item_Create(uint8_t typeItem, char *text, char *key, char *value, StrArray *list)
{
    HttpParser_HeaderValueList_Item *result  = g_Mallocf( sizeof(HttpParser_HeaderValueList_Item) );
    result->typeItem     = typeItem;
    result->text         = ustr_StrNew(text);
    result->key          = ustr_StrNew(key);
    result->value        = ustr_StrNew(value);
    result->list         = list;
    return result;
}

void httpParser_HeaderValueList_Item_Destroy(HttpParser_HeaderValueList_Item *v)
{
    if (v == NULL) {
        return;
    }
    
    free(v->text);
    free(v->key);
    free(v->value);
    sa_Destroy(v->list);
    free(v);
}