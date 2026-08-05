#include "file-mapping.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

struct _CFileMapping
{
    const void* data;
    size_t      size;
    uint32_t    references;
#if defined(_WIN32)
    HANDLE file;
    HANDLE mapping;
#else
    int file;
#endif
};

CFileMapping* c_file_mapping_open (const char* path)
{
    CFileMapping* result;

    if (path == NULL) {
        errno = EINVAL;
        return NULL;
    }
    result = (CFileMapping*)c_calloc (1, sizeof (*result));
    if (result == NULL) {
        return NULL;
    }
    result->references = 1;
#if defined(_WIN32)
    {
        LARGE_INTEGER size;

        result->file =
            CreateFileA (path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (result->file == INVALID_HANDLE_VALUE) {
            c_free (result);
            errno = ENOENT;
            return NULL;
        }
        if (!GetFileSizeEx (result->file, &size) || size.QuadPart < 0 || (uint64_t)size.QuadPart > SIZE_MAX) {
            CloseHandle (result->file);
            c_free (result);
            errno = EOVERFLOW;
            return NULL;
        }
        result->size = (size_t)size.QuadPart;
        if (result->size != 0) {
            result->mapping = CreateFileMappingA (result->file, NULL, PAGE_READONLY, 0, 0, NULL);
            if (result->mapping == NULL) {
                CloseHandle (result->file);
                c_free (result);
                errno = EIO;
                return NULL;
            }
            result->data = MapViewOfFile (result->mapping, FILE_MAP_READ, 0, 0, 0);
            if (result->data == NULL) {
                CloseHandle (result->mapping);
                CloseHandle (result->file);
                c_free (result);
                errno = EIO;
                return NULL;
            }
        }
    }
#else
    {
        struct stat status;

        result->file = open (path, O_RDONLY);
        if (result->file < 0) {
            c_free (result);
            return NULL;
        }
        if (fstat (result->file, &status) != 0 || status.st_size < 0 || (uintmax_t)status.st_size > SIZE_MAX) {
            close (result->file);
            c_free (result);
            errno = EOVERFLOW;
            return NULL;
        }
        result->size = (size_t)status.st_size;
        if (result->size != 0) {
            result->data = mmap (NULL, result->size, PROT_READ, MAP_PRIVATE, result->file, 0);
            if (result->data == MAP_FAILED) {
                close (result->file);
                c_free (result);
                return NULL;
            }
        }
    }
#endif
    return result;
}

const void* c_file_mapping_data (const CFileMapping* mapping)
{
    return mapping == NULL ? NULL : mapping->data;
}

size_t c_file_mapping_size (const CFileMapping* mapping)
{
    return mapping == NULL ? 0 : mapping->size;
}

CFileMapping* c_file_mapping_ref (CFileMapping* mapping)
{
    if (mapping == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (mapping->references == UINT32_MAX) {
        errno = EOVERFLOW;
        return NULL;
    }
    ++mapping->references;
    return mapping;
}

void c_file_mapping_unref (CFileMapping* mapping)
{
    if (mapping == NULL) {
        return;
    }
    if (--mapping->references != 0)
        return;
#if defined(_WIN32)
    if (mapping->data != NULL) {
        UnmapViewOfFile (mapping->data);
    }
    if (mapping->mapping != NULL) {
        CloseHandle (mapping->mapping);
    }
    if (mapping->file != INVALID_HANDLE_VALUE) {
        CloseHandle (mapping->file);
    }
#else
    if (mapping->data != NULL) {
        munmap ((void*)mapping->data, mapping->size);
    }
    if (mapping->file >= 0) {
        close (mapping->file);
    }
#endif
    c_free (mapping);
}

void c_file_mapping_free (CFileMapping* mapping)
{
    c_file_mapping_unref (mapping);
}
