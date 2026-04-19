/* 
 * File:   BuildTemplates.h
 * Author: sk
 *
 * Created on February 2, 2024, 8:11 PM
 */

#ifndef TEMPLATES_H
#define TEMPLATES_H

#include <stdlib.h>
#include <stdio.h>
#include "../utils/str_buf.h"
#include "../utils/utils_files.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    StrBuf *strBuf;
} BuildTemplates;


BuildTemplates *tpls_Create(const char *full_path_to_template);
BuildTemplates *tpls_Create_2(StrBuf *strBuf);
void            tpls_Destroy(BuildTemplates *bt);
void            tpls_ReplaceAll(BuildTemplates *bt, const char *found, const char *replace);
char           *tpls_GetValue(BuildTemplates *bt);

#ifdef __cplusplus
}
#endif

#endif /* TEMPLATES_H */

