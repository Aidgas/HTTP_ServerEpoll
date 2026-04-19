#include "utils_files.h"
#include "buffer.h"

//------------------------------------------------------------------------------
bool uf_FileExists(const char *path)
{
    FILE *file = fopen(path, "r");
    if (file != NULL) {
        fclose(file);
        return true;
    }
    
    return false;
}
//------------------------------------------------------------------------------
bool uf_IsDirectory(const char *pathname)
{
    struct stat sb;

    if (stat(pathname, &sb) == 0 && S_ISDIR(sb.st_mode)) {
        return true;
    }
    
    return false;
}
//------------------------------------------------------------------------------
bool uf_IsFile(const char *pathname)
{
    return ! uf_IsDirectory(pathname);
}
//------------------------------------------------------------------------------
bool uf_CreateFile(const char *pathname)
{
    if (   pathname == NULL
        || uf_FileExists(pathname)
        || uf_IsDirectory(pathname)
    ) {
        return false;
    }
    
    FILE *file = fopen(pathname, "w");
    if (file == NULL) {
        return false;
    }
    
    fclose(file);
    return true;
}
//------------------------------------------------------------------------------
uint64_t uf_GetFileSize(const char * filePath)
{
    FILE *file = fopen(filePath, "r");
    if (file == NULL) {
        return 0;
    }

    fseek(file, 0, SEEK_END);
    uint64_t len = (uint64_t) ftell(file);
    fclose(file);
    return len;
}
//------------------------------------------------------------------------------
int32_t uf_GetFileTimeLastModified(const char *filePath)
{
    struct stat b;
    if (!stat(filePath, &b)) {
        return b.st_mtime;
    }
    return 0;
}
//------------------------------------------------------------------------------
int32_t uf_GetFileTimeCreate(const char *filePath)
{
    struct stat b;
    if (!stat(filePath, &b)) {
        return b.st_ctime;
    }
    return 0;
}
//------------------------------------------------------------------------------
char *uf_FileGetContent(const char *fullpath)
{
    StrBuf *sBuf = sbuf_Create();
    
    if (uf_FileExists(fullpath) && uf_IsFile(fullpath)) {
        FILE *fp = fopen(fullpath, "rb");

        if (fp == NULL) {
            sbuf_Destroy(sBuf);
            return NULL;
        }
        
        char buffer[8192];
        int num_read = 0;

        while(true) {
            num_read = fread(buffer, 1, 8192, fp);

            if (num_read == 0) { 
                break;
            }
            
            sbuf_Add(sBuf, buffer, num_read);
        }
        
        fclose(fp);
    }
    
    char *result = sbuf_ToString(sBuf);
    sbuf_Destroy(sBuf);
    
    return result;
}
//------------------------------------------------------------------------------
bool uf_FilePutContent_Buffer(const char *fullpath, Buffer *data)
{
    if (   fullpath == NULL
        || uf_FileExists(fullpath)
        || uf_IsDirectory(fullpath)
        || data == NULL
    ) {
        return false;
    }
    
    FILE *file = fopen(fullpath, "w");
    if (file == NULL) {
        return false;
    }
    
    bool result = fwrite(data->ptr, data->len, 1, file) == data->len;
    fclose(file);
    return result;
}
//------------------------------------------------------------------------------
bool uf_FilePutContent_BufferR(const char *fullpath, Buffer *data)
{
    if (   fullpath == NULL
        || uf_IsDirectory(fullpath)
        || data == NULL
    ) {
        return false;
    }
    
    FILE *file = fopen(fullpath, "w");
    if (file == NULL) {
        return false;
    }
    
    bool result = fwrite(data->ptr, data->len, 1, file) == data->len;
    fclose(file);
    return result;
}
//------------------------------------------------------------------------------
bool uf_DeleteFile(const char *fullpath) {
    
    if (! (uf_FileExists(fullpath) && uf_IsFile(fullpath))) {
        return false;
    }
    
    return remove(fullpath) == 0;
}
//------------------------------------------------------------------------------
StrArray *uf_GetFilesInDir_ByExt(const char *pathToDir, const char *ext)
{
    if (     ! uf_FileExists(pathToDir)
          || ! uf_IsDirectory(pathToDir)
    ) {
        return NULL;
    }
    
    DIR *d = opendir(pathToDir);
    
    if(d == NULL) { 
        return NULL;
    }
    
    StrArray *result = sa_Create();
    
    struct dirent *dir = readdir(d);
    while (dir != NULL)
    {
        if(dir->d_type == DT_REG) {
            const char *dot = strrchr(dir->d_name, '.');
            
            if (    dot != NULL
                &&  strcasecmp(dot + 1, ext) == 0
            ) {
                sa_Add(result, dir->d_name);
            }
        }
        
        dir = readdir(d);
    }
    
    closedir(d);
    
    return result;
}
//------------------------------------------------------------------------------