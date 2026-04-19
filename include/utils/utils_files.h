/* 
 * File:   UtilsFiles.h
 * Author: sk
 *
 * Created on February 2, 2024, 12:49 PM
 */

#ifndef UTILSFILES_H
#define UTILSFILES_H

#define _GNU_SOURCE

#include <stdio.h>
#include <stdint.h>
#include <sys/stat.h>
#include <stdbool.h>
#include <sys/types.h>
#include <dirent.h>

#include "../utils/str_buf.h"
#include "../utils/str_array.h"
#include "../utils/buffer.h"

#ifdef __cplusplus
extern "C" {
#endif

bool       uf_FileExists(const char *path);
bool       uf_IsDirectory(const char *pathname);
bool       uf_IsFile(const char *pathname);
bool       uf_CreateFile(const char *pathname);
uint64_t   uf_GetFileSize(const char * filePath);
int32_t    uf_GetFileTimeLastModified(const char *filePath);
int32_t    uf_GetFileTimeCreate(const char *filePath);
char      *uf_FileGetContent(const char *fullpath);
bool       uf_FilePutContent_Buffer(const char *fullpath, Buffer *data);
bool       uf_FilePutContent_BufferR(const char *fullpath, Buffer *data);
bool       uf_DeleteFile(const char *fullpath);
StrArray  *uf_GetFilesInDir_ByExt(const char *pathToDir, const char *ext);

#ifdef __cplusplus
}
#endif

#endif /* UTILSFILES_H */

