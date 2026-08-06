#ifndef CLIB_GLIB_COMPAT_H
#define CLIB_GLIB_COMPAT_H

#include <clib/ascii.h>
#include <clib/array.h>
#include <clib/byte-array.h>
#include <clib/file.h>
#include <clib/hash-table.h>
#include <clib/macro.h>
#include <clib/memory.h>
#include <clib/path.h>
#include <clib/pointer-array.h>
#include <clib/stdio.h>
#include <clib/string-util.h>
#include <clib/types.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef char gchar;
typedef signed char gint8;
typedef unsigned char guint8;
typedef int16_t gint16;
typedef uint16_t guint16;
typedef int32_t gint32;
typedef uint32_t guint32;
typedef int gint;
typedef unsigned int guint;
typedef long glong;
typedef unsigned long gulong;
typedef int64_t gint64;
typedef uint64_t guint64;
typedef size_t gsize;
typedef int64_t gssize;
typedef double gdouble;
typedef float gfloat;
typedef bool gboolean;
typedef void* gpointer;
typedef const void* gconstpointer;

typedef CDestroyNotify GDestroyNotify;
typedef CFunc GFunc;
typedef CHFunc GHFunc;
typedef CCompareFunc GCompareFunc;
typedef CCompareDataFunc GCompareDataFunc;
typedef CEqualFunc GEqualFunc;
typedef CHashFunc GHashFunc;
typedef CArray GArray;
typedef CPointerArray GPtrArray;
typedef CByteArray GByteArray;
typedef CHashTable GHashTable;

#ifndef TRUE
#define TRUE true
#endif

#ifndef FALSE
#define FALSE false
#endif

#ifndef G_BEGIN_DECLS
#define G_BEGIN_DECLS C_BEGIN_EXTERN_C
#endif

#ifndef G_END_DECLS
#define G_END_DECLS C_END_EXTERN_C
#endif

#ifndef G_N_ELEMENTS
#define G_N_ELEMENTS C_N_ELEMENTS
#endif

#define g_malloc c_malloc
#define g_malloc0 c_malloc0
#define g_malloc_n c_malloc_array
#define g_malloc0_n c_calloc_array
#define g_realloc c_realloc
#define g_realloc_n c_realloc_array
#define g_memdup2 c_memdup
#define g_free c_free
#define g_clear_pointer c_clear_pointer
#define g_steal_pointer c_steal_pointer
#define g_new(type, count) ((type*)c_malloc_array ((count), sizeof (type)))
#define g_new0(type, count) ((type*)c_calloc_array ((count), sizeof (type)))
#define g_renew(type, mem, count) ((type*)c_realloc_array ((mem), (count), sizeof (type)))
#define g_autofree

#define g_strdup c_strdup
#define g_strndup c_strndup
#define g_strnfill c_strnfill
#define g_stpcpy c_stpcpy
#define g_strlcpy c_strlcpy
#define g_strlcat c_strlcat
#define g_strstr_len c_strstr_len
#define g_strrstr c_strrstr
#define g_strreverse c_strreverse
#define g_str_has_prefix c_str_has_prefix
#define g_str_has_suffix c_str_has_suffix
#define g_str_is_ascii c_str_is_ascii
#define g_ascii_isalnum c_ascii_isalnum
#define g_ascii_isalpha c_ascii_isalpha
#define g_ascii_iscntrl c_ascii_iscntrl
#define g_ascii_isdigit c_ascii_isdigit
#define g_ascii_isgraph c_ascii_isgraph
#define g_ascii_islower c_ascii_islower
#define g_ascii_isprint c_ascii_isprint
#define g_ascii_ispunct c_ascii_ispunct
#define g_ascii_isspace c_ascii_isspace
#define g_ascii_isupper c_ascii_isupper
#define g_ascii_isxdigit c_ascii_isxdigit
#define g_ascii_tolower c_ascii_tolower
#define g_ascii_toupper c_ascii_toupper
#define g_ascii_digit_value c_ascii_digit_value
#define g_ascii_xdigit_value c_ascii_xdigit_value
#define g_ascii_strcasecmp c_ascii_strcasecmp
#define g_ascii_strncasecmp c_ascii_strncasecmp
#define g_strjoinv c_strjoinv
#define g_strconcat c_strconcat
#define g_strdupv c_strdupv
#define g_strfreev c_strfreev
#define g_strv_length c_strv_length
#define g_strv_contains c_strv_contains
#define g_strv_equal c_strv_equal
#define g_str_hash c_str_hash
#define g_str_equal c_str_equal

#define G_FILE_TEST_EXISTS C_FILE_TEST_EXISTS
#define G_FILE_TEST_IS_REGULAR C_FILE_TEST_IS_REGULAR
#define G_FILE_TEST_IS_DIRECTORY C_FILE_TEST_IS_DIRECTORY
#define G_FILE_TEST_IS_SYMLINK C_FILE_TEST_IS_SYMLINK
#define G_FILE_TEST_IS_EXECUTABLE C_FILE_TEST_IS_EXECUTABLE
#define g_file_test c_file_test
#define g_mkstemp c_mkstemp
#define g_mkstemp_full c_mkstemp_full
#define g_build_path c_build_path
#define g_build_pathv c_build_pathv
#define g_build_filename c_build_filename
#define g_build_filenamev c_build_filenamev
#define g_path_is_absolute c_path_is_absolute
#define g_path_skip_root c_path_skip_root
#define g_path_get_basename c_path_basename
#define g_path_get_dirname c_path_dirname
#define g_canonicalize_filename c_path_canonicalize

#define g_fopen c_fopen
#define g_freopen c_freopen
#define g_remove c_remove
#define g_rename c_rename
#define g_access c_access
#define g_chdir c_chdir
#define g_unlink c_unlink
#define g_rmdir c_rmdir
#define g_chmod c_chmod
#define g_mkdir c_mkdir
#define g_open c_open
#define g_creat c_creat
#define g_close c_close

#define g_array_ref c_array_ref
#define g_array_unref c_array_unref
#define g_array_get_element_size c_array_element_size
#define g_array_binary_search c_array_binary_search

#define g_ptr_array_ref c_pointer_array_ref
#define g_ptr_array_unref c_pointer_array_unref
#define g_ptr_array_find c_pointer_array_find
#define g_ptr_array_find_with_equal_func c_pointer_array_find_with
#define g_ptr_array_extend c_pointer_array_extend
#define g_ptr_array_extend_and_steal c_pointer_array_extend_take
#define g_ptr_array_copy c_pointer_array_copy

#define g_byte_array_ref c_byte_array_ref
#define g_byte_array_unref c_byte_array_unref
#define g_byte_array_copy c_byte_array_copy
#define g_byte_array_append c_byte_array_append
#define g_byte_array_prepend c_byte_array_prepend
#define g_byte_array_remove_index c_byte_array_remove
#define g_byte_array_remove_index_fast c_byte_array_remove_fast
#define g_byte_array_remove_range c_byte_array_remove_range
#define g_byte_array_steal c_byte_array_steal
#define g_byte_array_free_to_bytes c_byte_array_to_bytes

#define g_hash_table_ref c_hash_table_ref
#define g_hash_table_unref c_hash_table_unref
#define g_hash_table_contains c_hash_table_contains
#define g_hash_table_find c_hash_table_find
#define g_hash_table_remove_all c_hash_table_remove_all
#define g_hash_table_steal_all c_hash_table_steal_all
#define g_hash_table_foreach c_hash_table_foreach
#define g_hash_table_foreach_remove c_hash_table_foreach_remove
#define g_hash_table_foreach_steal c_hash_table_foreach_steal

C_END_EXTERN_C

#endif
