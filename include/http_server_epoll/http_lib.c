#include "http_lib.h"
#include "../utils/utils_files.h"

//------------------------------------------------------------------------------
static StrArray *__ustr_StrSplit(const char *_str, char delimeter, unsigned int limit)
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
        if (_str[i] == '(') {
            for (; i < len_str; i++) {
                if (_str[i] == ')') {
                    break;
                }
            }
            continue;
        }
        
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
static MapSR *__ParseHeaders(char *buffer, uint32_t lenBuffer, uint32_t startPos, uint32_t *offsetLast)
{
    if (    buffer == NULL
        ||  lenBuffer == 0
    ) {
        return NULL;
    }
    
    MapSR *result = mapStrRef_Create();
    char *offsetBuffer;
    uint32_t offset = startPos;
    
    // parse headers
    while (offset < lenBuffer)
    {
        offsetBuffer = buffer + offset;
        while (offset < lenBuffer && buffer[offset++] != ':');
        
        //printf("offset: %d, %c\n", offset, buffer[offset]);
        
        char *key = ustr_StrNewLimit_2(offsetBuffer, lenBuffer, (buffer + offset - 1) - offsetBuffer);
        ustr_StrTrim(key);
        //printf("header: '%s'\n", header);
        
        if (strlen(key) == 0) {
            free(key);
            return result;
        }
        
        offsetBuffer = buffer + offset;
        while (offset < lenBuffer && buffer[offset++] != '\r');
        
        if (buffer[offset] != '\n') {
            //printf("'%c%c', offset: %d\n", buffer[offset - 1], buffer[offset], offset);
            free(key);
            return result;
        }
        
        offsetBuffer++;
        
        //printf("offset: %d, %c\n", offset, buffer[offset]);
        
        char *value = ustr_StrNewLimit_2(offsetBuffer, lenBuffer, (buffer + offset - 1) - offsetBuffer);
        ustr_StrTrim(value);
        //printf("value: '%s'\n", value);
        
        if (strlen(value) == 0) {
            free(key);
            free(value);
            return result;
        }
        
        StrArray *list = __ustr_StrSplit(value, ';', 0);
        
        if (list->len == 1) {
            StrArray *listValue   = __ustr_StrSplit(value, ',', 0);
            StrArray *keyValue    = __ustr_StrSplit(value, '=', 0);
            
            PArray *saveList = pa_Create((void (*)(void*)) &httpParser_HeaderValueList_Item_Destroy);
            
            if (listValue->len > 1) {
                sa_TrimAll(listValue);
                    
                pa_Add(   saveList
                        , httpParser_HeaderValueList_Item_Create(
                                          HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__LIST
                                        , NULL
                                        , NULL
                                        , NULL
                                        , listValue)
                          );
            }
            else if (keyValue->len == 2) {
                ustr_StrTrim(keyValue->list[0]);
                ustr_StrTrim(keyValue->list[1]);

                char *_value = keyValue->list[1];

                if (      strlen(_value) > 2
                       && _value[0] == '"'
                       && _value[ strlen(_value) - 1] == '"'
                ) {
                    char *newValue = ustr_StrSubstr(_value, 1, strlen(_value) - 2);

                    pa_Add(   saveList
                            , httpParser_HeaderValueList_Item_Create(
                                              HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__KEY_VALUE
                                            , NULL
                                            , keyValue->list[0]
                                            , newValue
                                            , NULL)
                              );

                    free(newValue);
                }  
                else {
                    pa_Add(   saveList
                            , httpParser_HeaderValueList_Item_Create(
                                              HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__KEY_VALUE
                                            , NULL
                                            , keyValue->list[0]
                                            , _value
                                            , NULL)
                            );
                }
                
                sa_Destroy(listValue);
            }
            else {
                pa_Add(saveList, httpParser_HeaderValueList_Item_Create(
                                          HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__TEXT
                                        , value
                                        , NULL
                                        , NULL
                                        , NULL)
                        );
                sa_Destroy(listValue);
            }
            
            sa_Destroy(keyValue);
            mapStrRef_Set(result, key, saveList, (void (*)(void*)) pa_Destroy);
        }
        else {
            PArray *saveList = pa_Create((void (*)(void*)) &httpParser_HeaderValueList_Item_Destroy);
            
            for (uint32_t index = 0; index < list->len; index++) {
                
                StrArray *listValue   = __ustr_StrSplit(list->list[ index ], ',', 0);
                StrArray *keyValue    = __ustr_StrSplit(list->list[ index ], '=', 0);
                
                if (listValue->len > 1) {
                    sa_TrimAll(listValue);
                    
                    pa_Add(   saveList
                            , httpParser_HeaderValueList_Item_Create(
                                              HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__LIST
                                            , NULL
                                            , NULL
                                            , NULL
                                            , listValue)
                              );
                    
                    sa_Destroy(keyValue);
                    continue;
                }
                else if (keyValue->len == 2) {
                    ustr_StrTrim(keyValue->list[0]);
                    ustr_StrTrim(keyValue->list[1]);
                    
                    char *_value = keyValue->list[1];
                    
                    if (      strlen(_value) > 2
                           && _value[0] == '"'
                           && _value[ strlen(_value) - 1] == '"'
                    ) {
                        char *newValue = ustr_StrSubstr(_value, 1, strlen(_value) - 2);
                        
                        pa_Add(   saveList
                                , httpParser_HeaderValueList_Item_Create(
                                                  HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__KEY_VALUE
                                                , NULL
                                                , keyValue->list[0]
                                                , newValue
                                                , NULL)
                                  );
                        
                        free(newValue);
                    }  
                    else {
                        pa_Add(   saveList
                                , httpParser_HeaderValueList_Item_Create(
                                                  HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__KEY_VALUE
                                                , NULL
                                                , keyValue->list[0]
                                                , _value
                                                , NULL)
                                );
                    }
                }
                else {
                    pa_Add(   saveList
                            , httpParser_HeaderValueList_Item_Create(
                                              HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__TEXT
                                            , list->list[ index ]
                                            , NULL
                                            , NULL
                                            , NULL)
                            );
                }
                
                sa_Destroy(keyValue);
                sa_Destroy(listValue);
            }
            
            mapStrRef_Set(result, key, saveList, (void (*)(void*)) pa_Destroy);
        }
        
        sa_Destroy(list);
        
        //mapStrStr_Set(result->headers, key, value);
        free(key);
        free(value);
        
        if (    offset + 2 < lenBuffer 
             && buffer[offset + 1] == '\r'
             && buffer[offset + 2] == '\n'
        ) {
            offset += 2 + 1; // next chat \r\n< >
            break;
        }
    }
    
    if (offsetLast != NULL) {
        *offsetLast = offset;
    }
    return result;
}
//------------------------------------------------------------------------------
HttpParser *httpParser_Create(char *buffer, uint32_t lenBuffer)
{
    HttpParser *result        = g_Mallocf( sizeof(HttpParser) );
    result->method            = NULL;
    result->url               = NULL;
    result->host              = NULL;
    result->version           = NULL;
    result->body              = buf_Create();
    result->headers           = NULL;
    result->urlParams         = NULL;
    result->multiparts        = NULL;
    result->haveError         = true;
    result->isMultipart       = false;
    result->port              = 80;
    
    if (lenBuffer < 10) {
        return result;
    }
    
    //uint32_t lenBuffer = strlen(buffer);
    //printf("lenBuffer: '%d'\n", lenBuffer);
    
    // Метод URI HTTP/Версия протокола
    char *method = NULL;
    uint32_t offset = 0;
    while (offset < lenBuffer && buffer[offset++] != ' ');
    
    //printf("offset: %d, %c\n", offset, buffer[offset]);
    
    method = ustr_StrNewLimit_2(buffer, lenBuffer, offset - 1);
    
    if (! (    strcmp(method, "GET") == 0
            || strcmp(method, "OPTIONS") == 0
            || strcmp(method, "HEAD") == 0
            || strcmp(method, "POST") == 0
            || strcmp(method, "PUT") == 0
            || strcmp(method, "DELETE") == 0
            || strcmp(method, "TRACE") == 0
            || strcmp(method, "PATCH") == 0
            || strcmp(method, "LINK") == 0
            || strcmp(method, "UNLINK") == 0
    )) {
        free(method);
        return result;
    }
    
    result->method = method;
    
    char *offsetBuffer = buffer + offset;
    while (offset < lenBuffer && buffer[offset++] != ' ');
    
    //printf("offset: %d, %c\n", offset, buffer[offset]);
    
    char *url = ustr_StrNewLimit_2(offsetBuffer, lenBuffer, (buffer + offset - 1) - offsetBuffer);
    //printf("url: '%s'\n", url);
    
    if (strlen(url) == 0) {
        free(url);
        return result;
    }
    
    // Parse query parameters
    bool foundQuestionChar = false;
    for (int j = 0, _len = strlen(url); j < _len; j++) {
        if (url[j] == '?') {
            
            result->urlParams = mapStrStr_Create();
            
            foundQuestionChar = true;
            result->url = ustr_StrNewLimit(url, j);
            //printf("== '%s'\n", url + j + 1);
            
            int _offset = j + 1;
            
            for (; j < _len; j++) {
                char *item = NULL;
                
                if (url[j] == '&') {
                    item = ustr_StrNewLimit(url + _offset, j - _offset);
                    _offset = j + 1;
                }
                else if (j == _len - 1) {
                    item = ustr_StrNewLimit(url + _offset, j - _offset + 1);
                }
                
                if (item != NULL) {
                    //printf("item: '%s'\n", item);
                    
                    int lenItem = ustr_StrTrim(item);
                    
                    bool foundEquallyChar = false;
                    int posEquallyChar;
                    
                    for (posEquallyChar = 0; posEquallyChar < lenItem; posEquallyChar++) {
                        if (item[ posEquallyChar ] == '=') {
                            foundEquallyChar = true;
                            break;
                        }
                    }
                    
                    if (foundEquallyChar) {
                        char *paramKeyName = ustr_StrNewLimit(item, posEquallyChar);
                        ustr_StrTrim(paramKeyName);
                        //printf("paramKeyName: '%s'\n", paramKeyName);
                        
                        char *paramValue = ustr_StrNew(item + posEquallyChar + 1);
                        ustr_StrTrim(paramValue);
                        //printf("paramValue: '%s'\n", paramValue);
                        
                        //free(paramValue);
                        
                        mapStrStr_Set(result->urlParams, paramKeyName, paramValue);
                        
                        free(paramKeyName);
                    }
                    else {
                        mapStrStr_Set(result->urlParams, item, NULL);
                    }
                    
                    free(item);
                }
            }
            
            break;
        }
    }
    
    if (! foundQuestionChar) {
        result->url = ustr_StrNew(url);
    }
    free(url);
    
    offsetBuffer = buffer + offset;
    while (offset < lenBuffer && buffer[offset++] != '/');
    
    //printf("offset: %d, %c\n", offset, buffer[offset]);
    
    char *constHTTP = ustr_StrNewLimit_2(offsetBuffer, lenBuffer, (buffer + offset - 1) - offsetBuffer);
    //printf("constHTTP: '%s'\n", constHTTP);
    
    if (strcmp(constHTTP, "HTTP") != 0) {
        free(constHTTP);
        return result;
    }
    free(constHTTP);
    
    offsetBuffer = buffer + offset;
    while (offset < lenBuffer && buffer[offset++] != '\r');
    
    if (buffer[offset] != '\n') {
        return result;
    }
    
    //printf("offset: %d, %c\n", offset, buffer[offset]);
    
    char *versionHttp = ustr_StrNewLimit_2(offsetBuffer, lenBuffer, (buffer + offset - 1) - offsetBuffer);
    //printf("versionHttp: '%s'\n", versionHttp);
    
    if (strcmp(versionHttp, "1.1") != 0) {
        free(versionHttp);
        return result;
    }
    
    offset++;
    result->version = versionHttp;
    result->headers = __ParseHeaders(buffer, lenBuffer, offset, &offset);
    
    MapSR_Iterator *Iterator = mapStrRef_Iterator_Create(result->headers);
    MapSRNodePair *item = mapStrRef_Iterator_GetNext(Iterator);

    while (item != NULL) {
        PArray *list = item->value;
        //printf("\t'%s' => [len: %d]\n", item->key, list->len);
        
        if (strcasecmp(item->key, "host") == 0 && list->len == 1) {
            HttpParser_HeaderValueList_Item *itemList = list->list[ 0 ];
            
            regmatch_t pmatch[3];
            regex_t regex;
            int reti = regcomp(&regex, "^(\\S+):(\\S+)$", REG_EXTENDED);
            if (reti == 0) {
                reti = regexec(&regex, itemList->text, 3, pmatch, 0);
                if (!reti) {
                    //printf("Match %d %d\n", pmatch[2].rm_so, pmatch[2].rm_eo);

                    char *hostName = ustr_StrNewLimit(itemList->text + pmatch[1].rm_so, pmatch[1].rm_eo - pmatch[1].rm_so);
                    char *port     = ustr_StrNewLimit(itemList->text + pmatch[2].rm_so, pmatch[2].rm_eo - pmatch[2].rm_so);

                    //printf("hostName: '%s'\n", hostName);
                    //printf("port: '%s'\n", port);
                    
                    result->host = ustr_StrNew(hostName);
                    result->port = atoi(port);

                    free(hostName);
                    free(port);
                }
                else if (reti == REG_NOMATCH) {
                    //printf("No match '%s' - '%s'\n", host, "^(\\S+):(\\S+)$");
                    result->host = ustr_StrNew(itemList->text);
                }
                /*else if (reti == REG_NOMATCH) {
                    //regerror(reti, &regex, buf, BUFSIZZ);
                    //printf("Regex match failed: %s\n", buf);
                    
                    result->host = str_up(value);
                }*/
                regfree(&regex);
            }
            
            break;
        }

        item = mapStrRef_Iterator_GetNext(Iterator);
    }

    mapStrRef_Iterator_Destroy(Iterator);
    
    if (offset < lenBuffer) {
        buf_AddData(result->body, buffer + offset, lenBuffer - offset);
    }
    
    result->haveError = false;
    return result;
}
//------------------------------------------------------------------------------
void httpParser_Destroy(HttpParser *httpParser)
{
    if (httpParser == NULL) {
        return;
    }
    
    free(httpParser->method);
    free(httpParser->host);
    free(httpParser->url);
    free(httpParser->version);
    buf_Destroy(httpParser->body);
    
    mapStrRef_Destroy(httpParser->headers);
    mapStrStr_Destroy(httpParser->urlParams);
    
    free(httpParser);
}
//------------------------------------------------------------------------------
void __print_Headers(MapSR *headers)
{
    if (headers == NULL) {
        return;
    }
    
    MapSR_Iterator *Iterator = mapStrRef_Iterator_Create(headers);
    MapSRNodePair *item = mapStrRef_Iterator_GetNext(Iterator);

    while (item != NULL) {
        PArray *list = item->value;
        printf("\t'%s' => [len: %u]\n", item->key, list->len);

        for (uint32_t k = 0; k < list->len; k++) {
            HttpParser_HeaderValueList_Item *itemList = list->list[ k ];

            if (itemList->typeItem == HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__TEXT) {
                printf("\t\ttype: text: '%s'\n", itemList->text);
            }
            else if (itemList->typeItem == HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__LIST) {
                StrArray *listValue = itemList->list;

                printf("\t\ttype: list [%u]:\n", listValue->len);

                for (uint32_t i = 0; i < listValue->len; i++) {
                    printf("\t\t\t'%s'\n", listValue->list[ i ]);
                }
            }
            else if (itemList->typeItem == HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__KEY_VALUE) {
                printf("\t\ttype: key::value: '%s' -> '%s'\n", itemList->key, itemList->value);
            }
        }

        item = mapStrRef_Iterator_GetNext(Iterator);
    }

    mapStrRef_Iterator_Destroy(Iterator);
}
//------------------------------------------------------------------------------
void httpParser_DebugPrint(HttpParser *httpParser)
{
    if (httpParser == NULL) {
        return;
    }
    
    if (httpParser->haveError) {
        return;
    }
    
    printf("---------HttpParser:------------------------------------------------\n");
    if (httpParser->haveError) {
        printf("Error parse\n");
    }
    
    printf("Method: '%s'\n", httpParser->method);
    printf("Url: '%s'\n", httpParser->url);
    printf("Headers:\n");
    if (httpParser->headers == NULL) {
        printf(" NULL\n");
    }
    else {
        __print_Headers(httpParser->headers);
        
        /*MapSR_Iterator *Iterator = mapStrRef_Iterator_Create(httpParser->headers);
        MapSRNodePair *item = mapStrRef_Iterator_GetNext(Iterator);
        
        while (item != NULL) {
            PArray *list = item->value;
            printf("\t'%s' => [len: %u]\n", item->key, list->len);
            
            for (uint32_t k = 0; k < list->len; k++) {
                HttpParser_HeaderValueList_Item *itemList = list->list[ k ];
                
                if (itemList->typeItem == HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__TEXT) {
                    printf("\t\ttype: text: '%s'\n", itemList->text);
                }
                else if (itemList->typeItem == HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__LIST) {
                    StrArray *listValue = itemList->list;
                    
                    printf("\t\ttype: list [%u]:\n", listValue->len);
                    
                    for (uint32_t i = 0; i < listValue->len; i++) {
                        printf("\t\t\t'%s'\n", listValue->list[ i ]);
                    }
                }
                else if (itemList->typeItem == HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__KEY_VALUE) {
                    printf("\t\ttype: key::value: '%s' -> '%s'\n", itemList->key, itemList->value);
                }
            }
            
            item = mapStrRef_Iterator_GetNext(Iterator);
        }
        
        mapStrRef_Iterator_Destroy(Iterator);*/
    }

    printf("Host: '%s', port: '%hu'\n", httpParser->host, httpParser->port);
    printf("Body len: %u\n", httpParser->body->len);

    if (httpParser->urlParams != NULL) {
        printf("UrlParams:\n");
        
        MapSS_Iterator *Iterator = mapStrStr_Iterator_Create(httpParser->urlParams);
        MapSSNodePair *item = mapStrStr_Iterator_GetNext(Iterator);
        
        while (item != NULL) {
            printf("\t'%s' => '%s'\n", item->key, item->value);
            
            item = mapStrStr_Iterator_GetNext(Iterator);
        }
        
        mapStrStr_Iterator_Destroy(Iterator);
    }
    printf("-------------------------------------------------------------------\n");
}
//------------------------------------------------------------------------------
PArray *httpParser_GetHeader(HttpParser* httpParser, const char *name)
{
    if (httpParser == NULL || name == NULL) {
        return NULL;
    }
    
    PArray *result = NULL;
    
    MapSR_Iterator *Iterator = mapStrRef_Iterator_Create(httpParser->headers);
    MapSRNodePair *item = mapStrRef_Iterator_GetNext(Iterator);

    while (item != NULL) {
        
        if (strcasecmp(item->key, name) == 0) {
            result = item->value;
            break;
        }

        item = mapStrRef_Iterator_GetNext(Iterator);
    }

    mapStrRef_Iterator_Destroy(Iterator);
    return result;
}
//------------------------------------------------------------------------------
bool httpParser_ExistHeader(HttpParser* httpParser, const char *name)
{
    if (httpParser == NULL || name == NULL) {
        return false;
    }
    
    bool result = false;
    
    MapSR_Iterator *Iterator = mapStrRef_Iterator_Create(httpParser->headers);
    MapSRNodePair *item = mapStrRef_Iterator_GetNext(Iterator);

    while (item != NULL)
    {
        if (strcasecmp(item->key, name) == 0)
        {
            result = true;
            break;
        }

        item = mapStrRef_Iterator_GetNext(Iterator);
    }

    mapStrRef_Iterator_Destroy(Iterator);
    return result;
}
//------------------------------------------------------------------------------
HttpParser_HeaderValueList_Item *httpParser_GetHeader_ByFirstText(HttpParser* httpParser, const char *name)
{
    if (httpParser == NULL || name == NULL) {
        return NULL;
    }
    
    HttpParser_HeaderValueList_Item *result = NULL;
    
    MapSR_Iterator *Iterator = mapStrRef_Iterator_Create(httpParser->headers);
    MapSRNodePair *item = mapStrRef_Iterator_GetNext(Iterator);

    while (item != NULL)
    {
        if (strcasecmp(item->key, name) == 0)
        {
            PArray *list = item->value;
            
            if (list != NULL && list->len == 1)
            {
                HttpParser_HeaderValueList_Item *itemValue = list->list[ 0 ];
                        
                if (itemValue->typeItem == HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__TEXT)
                {
                    result = itemValue;
                }
            }
            
            break;
        }
        
        item = mapStrRef_Iterator_GetNext(Iterator);
    }

    mapStrRef_Iterator_Destroy(Iterator);
    return result;
}
//------------------------------------------------------------------------------
bool httpParser_HeaderIsText(HttpParser* httpParser, const char *name)
{
    if (httpParser == NULL || name == NULL) {
        return false;
    }
    
    bool result = false;
    HttpParser_HeaderValueList_Item *value;
    
    MapSR_Iterator *Iterator = mapStrRef_Iterator_Create(httpParser->headers);
    MapSRNodePair *item = mapStrRef_Iterator_GetNext(Iterator);

    while (item != NULL) {
        
        if (strcasecmp(item->key, name) == 0) {
            value = item->value;
            result = value->typeItem == HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__TEXT;
            break;
        }

        item = mapStrRef_Iterator_GetNext(Iterator);
    }

    mapStrRef_Iterator_Destroy(Iterator);
    return result;
}
//------------------------------------------------------------------------------
bool httpParser_HeaderIsKeyValue(HttpParser* httpParser, const char *name)
{
    
}
//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
BuilHttp *bildHttp_Create()
{
    BuilHttp *result = g_Mallocf( sizeof(BuilHttp) );
    result->buf = sbuf_Create();
    return result;
}
//------------------------------------------------------------------------------
void bildHttp_Destroy(BuilHttp *br)
{
    if (br == NULL) {
        return;
    }
    
    sbuf_Destroy(br->buf);
    free(br);
}
//------------------------------------------------------------------------------
void bildHttp_AddFirstHeader(BuilHttp *br, uint16_t code_response, const char *word_response)
{
    if (br == NULL) {
        return;
    }
    
    sbuf_AddStr(br->buf, "HTTP/1.1 ");
    
    char str[12];
    snprintf(str, 12, "%d", code_response);
    sbuf_AddStr(br->buf, str);
    sbuf_AddStr(br->buf, " ");
    sbuf_AddStr(br->buf, word_response);
    sbuf_AddStr(br->buf, "\r\n");
}
//------------------------------------------------------------------------------
void bildHttp_AddHeader(BuilHttp *br, const char *key, const char *value)
{
    if (br == NULL) {
        return;
    }
    
    sbuf_AddStr(br->buf, key);
    sbuf_AddStr(br->buf, ": ");
    sbuf_AddStr(br->buf, value);
    sbuf_AddStr(br->buf, "\r\n");
}
//------------------------------------------------------------------------------
void bildHttp_AddHeaderIntValue(BuilHttp *br, const char *key, int value)
{
    if (br == NULL) {
        return;
    }
    
    sbuf_AddStr(br->buf, key);
    sbuf_AddStr(br->buf, ": ");
    
    char *intValue = ustr_IntToStr(value, NULL, 0);
    
    sbuf_AddStr(br->buf, intValue);
    
    free(intValue);
    
    sbuf_AddStr(br->buf, "\r\n");
}
//------------------------------------------------------------------------------
void bildHttp_AddEndHeaders(BuilHttp *br)
{
    if (br == NULL) {
        return;
    }
    
    sbuf_AddStr(br->buf, "\r\n");
}
//------------------------------------------------------------------------------
void bildHttp_AddBody(BuilHttp *br, const char *body)
{
    if (br == NULL) {
        return;
    }
    
    sbuf_AddStr(br->buf, body);
}
//------------------------------------------------------------------------------
bool httpParser_Build_Multipart_FormData(HttpParser* httpParser)
{
    if (httpParser == NULL) {
        return false;
    }
    
    char *boundary = NULL;
    PArray *headerContentType = httpParser_GetHeader(httpParser, "Content-Type");

    if (headerContentType != NULL && headerContentType->len == 2)
    {
        HttpParser_HeaderValueList_Item *first  = headerContentType->list[0];
        HttpParser_HeaderValueList_Item *second = headerContentType->list[1];

        if (      first->typeItem == HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__TEXT
              &&  second->typeItem == HTTP_PARSER_HEADER_VALUE_LIST_TYPE_ITEM__KEY_VALUE
              &&  strcasecmp(first->text, "multipart/form-data") == 0
              &&  strcasecmp(second->key, "boundary") == 0
        ) {
            boundary = ustr_StrNewTwoStr("--", second->value);
        }
        else {
            return false;
        }
    }
    else {
        return false;
    }
    
    int32_t lenBoundary  = strlen(boundary);
    int32_t posNext      = ustr_StrPos( (char*) httpParser->body->ptr, httpParser->body->len, boundary, 0);
    int32_t posPrev      = 0;
    
    if (posNext == -1) {
        free(boundary);
        return false;
    }
    
    bool isEnd = false;
    uint32_t saveOffset = 0;
    httpParser->multiparts = pa_Create( (void (*)(void*)) &httpParser_HttpParser_Multipart_Destroy );
    
    int kk = 0;
    
    do {
        isEnd    = false;
        posPrev  = posNext;
        posNext  = ustr_StrPos( (char*) httpParser->body->ptr, httpParser->body->len, boundary, posNext + lenBoundary + 2);
        
        if (posNext == -1) {
            break;
        }
        
        if (     posNext > 2
             &&  httpParser->body->len - posNext >= 2
             &&  httpParser->body->ptr[ posNext - 2 ] == '-'
             &&  httpParser->body->ptr[ posNext - 1 ] == '-'
             &&  httpParser->body->ptr[ posNext + lenBoundary     ] == '-'
             &&  httpParser->body->ptr[ posNext + lenBoundary + 1 ] == '-'
        ) {
            isEnd = true;
        }
        
        MapSR *headers = __ParseHeaders( (char*) httpParser->body->ptr, httpParser->body->len, posPrev + lenBoundary + 2, &saveOffset);
        //__print_Headers(headers);
        
        Buffer *data = buf_Create();
        buf_AddData(data, httpParser->body->ptr + saveOffset, posNext - 2 - saveOffset);
        
        char *savePath = ustr_FromFmt("/home/sk/__Projects__/HTTP_ServerEpoll/dist/Debug/GNU-Linux/%d", kk++);
        uf_FilePutContent_BufferR(savePath, data);
        free(savePath);
        
        pa_Add(httpParser->multiparts, httpParser_HttpParser_Multipart_Create(headers, data));
    }
    while (! isEnd);
    
    buf_Destroy(httpParser->body);
    httpParser->body         = buf_Create();
    httpParser->isMultipart  = true;
    
    free(boundary);
    return true;
}
//------------------------------------------------------------------------------