#include "templates.h"

//------------------------------------------------------------------------------
BuildTemplates *tpls_Create(const char *full_path_to_template)
{
    if (! uf_IsFile(full_path_to_template)) {
        //printf("BuildTemplatesCreate: error open '%s'\n", full_path_to_template);
        return NULL;
    }
    
    BuildTemplates *result  = g_Mallocf(sizeof(BuildTemplates));
    result->strBuf          = sbuf_Create();
    
    FILE *fp = fopen(full_path_to_template, "rb");
    
    if (fp == NULL) {
        //printf("BuildTemplatesCreate: error fopen '%s'\n", full_path_to_template);
        return NULL;
    }
    
    char buffer[8192];
    int num_read;
    
    for (;;) {
        num_read = fread(buffer, 1, 8192, fp);
        if (num_read == 0) { 
            break;
        }
        
        sbuf_Add(result->strBuf, buffer, num_read);
    }
    
    fclose(fp);
    return result;
}
//------------------------------------------------------------------------------
BuildTemplates *tpls_Create_2(StrBuf *strBuf)
{
    if (strBuf == NULL) {
        return NULL;
    }
    
    BuildTemplates *result = g_Mallocf( sizeof(BuildTemplates) );
    result->strBuf = sbuf_Create_2(strBuf);
    
    return result;
}
//------------------------------------------------------------------------------
void tpls_Destroy(BuildTemplates *bt)
{
    if (bt == NULL) {
        return;
    }
    
    sbuf_Destroy(bt->strBuf);
    free(bt);
}
//------------------------------------------------------------------------------
void tpls_ReplaceAll(BuildTemplates *bt, const char *found, const char *replace)
{
    if (bt == NULL) {
        return;
    }
    
    sbuf_ReplaceAll(bt->strBuf, found, strlen(found), replace, strlen(replace));
}
//------------------------------------------------------------------------------
char *tpls_GetValue(BuildTemplates *bt)
{
    if (bt == NULL) {
        return NULL;
    }
    
    return bt->strBuf->buf;
}
//------------------------------------------------------------------------------