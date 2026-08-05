#include "mapped-file.h"

CMappedFile* c_mapped_file_open (const char* path)
{
    return c_file_mapping_open (path);
}

CMappedFile* c_mapped_file_ref (CMappedFile* mapping)
{
    return c_file_mapping_ref (mapping);
}

void c_mapped_file_unref (CMappedFile* mapping)
{
    c_file_mapping_unref (mapping);
}

const void* c_mapped_file_data (const CMappedFile* mapping)
{
    return c_file_mapping_data (mapping);
}

size_t c_mapped_file_size (const CMappedFile* mapping)
{
    return c_file_mapping_size (mapping);
}

void c_mapped_file_free (CMappedFile* mapping)
{
    c_file_mapping_free (mapping);
}
