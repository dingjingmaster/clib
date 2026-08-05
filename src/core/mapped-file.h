#ifndef CLIB_MAPPED_FILE_H
#define CLIB_MAPPED_FILE_H

#include <clib/file-mapping.h>
#include <clib/macro.h>

C_BEGIN_EXTERN_C

typedef CFileMapping CMappedFile;

C_API CMappedFile* c_mapped_file_open (const char* path);
C_API CMappedFile* c_mapped_file_ref (CMappedFile* mapping);
C_API void         c_mapped_file_unref (CMappedFile* mapping);
C_API const void*  c_mapped_file_data (const CMappedFile* mapping);
C_API size_t       c_mapped_file_size (const CMappedFile* mapping);
C_API void         c_mapped_file_free (CMappedFile* mapping);

C_END_EXTERN_C

#endif
