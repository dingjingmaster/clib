#ifndef CLIB_GLIB_COMPAT_H
#define CLIB_GLIB_COMPAT_H

#include <clib/ascii.h>
#include <clib/array.h>
#include <clib/byte-array.h>
#include <clib/channel.h>
#include <clib/context.h>
#include <clib/file.h>
#include <clib/hash-iterator.h>
#include <clib/hash-table.h>
#include <clib/list.h>
#include <clib/log.h>
#include <clib/macro.h>
#include <clib/memory.h>
#include <clib/option.h>
#include <clib/path.h>
#include <clib/poll.h>
#include <clib/pointer-array.h>
#include <clib/queue.h>
#include <clib/sequence.h>
#include <clib/sequence-iterator.h>
#include <clib/slist.h>
#include <clib/source.h>
#include <clib/stdio.h>
#include <clib/string-util.h>
#include <clib/test.h>
#include <clib/tree.h>
#include <clib/tree-iterator.h>
#include <clib/types.h>
#include <clib/uri.h>
#include <clib/variant.h>
#include <clib/variant-builder.h>
#include <clib/variant-iterator.h>
#include <clib/variant-serialize.h>

#include <errno.h>
#include <stdbool.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

C_BEGIN_EXTERN_C

typedef char gchar;
typedef unsigned char guchar;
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
typedef CQuark GQuark;
typedef double gdouble;
typedef float gfloat;
typedef bool gboolean;
typedef void* gpointer;
typedef const void* gconstpointer;

typedef CDestroyNotify GDestroyNotify;
typedef CFunc GFunc;
typedef CHFunc GHFunc;
typedef COptionTranslateFunc GTranslateFunc;
typedef CCompareFunc GCompareFunc;
typedef CCompareDataFunc GCompareDataFunc;
typedef CEqualFunc GEqualFunc;
typedef CHashFunc GHashFunc;
typedef CArray GArray;
typedef CPointerArray GPtrArray;
typedef CByteArray GByteArray;
typedef CBytes GBytes;
typedef CList GList;
typedef CListNode GListNode;
typedef CSList GSList;
typedef CSListNode GSListNode;
typedef CQueue GQueue;
typedef CSequence GSequence;
typedef CSequenceIterator GSequenceIter;
typedef CTree GTree;
typedef CTreeNode GTreeNode;
typedef CTreeIterator GTreeIter;
typedef CUriObject GUri;
typedef CUriFlags GUriFlags;
typedef CUriError GUriError;
typedef CHashTable GHashTable;
typedef struct
{
    CHashIterator* impl;
} GHashTableIter;
typedef CContext GMainContext;
typedef CSource GSource;
typedef CSourceFuncs GSourceFuncs;
typedef CSourceFunc GSourceFunc;
typedef CSourceDestroyNotify GDestroyNotifyCompat;
typedef CChannel GIOChannel;
typedef CChannelMode GIOChannelMode;
typedef CChannelBufferMode GIOChannelBufferMode;
typedef CCharsetEncoding GCharsetEncoding;
typedef short GIOCondition;
typedef enum
{
    G_IO_STATUS_ERROR,
    G_IO_STATUS_NORMAL,
    G_IO_STATUS_EOF,
    G_IO_STATUS_AGAIN
} GIOStatus;
typedef enum
{
    G_IO_CHANNEL_ERROR_FBIG,
    G_IO_CHANNEL_ERROR_INVAL,
    G_IO_CHANNEL_ERROR_IO,
    G_IO_CHANNEL_ERROR_ISDIR,
    G_IO_CHANNEL_ERROR_NOSPC,
    G_IO_CHANNEL_ERROR_NXIO,
    G_IO_CHANNEL_ERROR_OVERFLOW,
    G_IO_CHANNEL_ERROR_PIPE,
    G_IO_CHANNEL_ERROR_FAILED
} GIOError;
typedef CVariant GVariant;
typedef CVariantBuilder GVariantBuilder;
typedef CVariantIterator GVariantIter;
typedef CVariantType GVariantType;
typedef CVariantClass GVariantClass;
typedef CLogLevel GLogLevel;
typedef CLogLevelMask GLogLevelMask;
typedef CLogField GLogField;
typedef CLogFunc GLogFunc;
typedef CTestResult GTestResult;
typedef CTestTrapResult GTestTrapResult;
typedef void GError;
typedef COptionContext GOptionContext;
typedef COptionGroup GOptionGroup;
typedef int GOptionArg;
typedef int GOptionFlags;
typedef struct
{
    const gchar* longName;
    gchar        shortName;
    gint         flags;
    GOptionArg   arg;
    gpointer     argData;
    const gchar* description;
    const gchar* argDescription;
} GOptionEntry;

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

#define G_SOURCE_CONTINUE TRUE
#define G_SOURCE_REMOVE FALSE
#define G_IO_IN C_POLL_IN
#define G_IO_OUT C_POLL_OUT
#define G_IO_ERR C_POLL_ERR
#define G_IO_HUP C_POLL_HUP

#define G_OPTION_FLAG_NONE C_OPTION_FLAG_NONE
#define G_OPTION_FLAG_HIDDEN C_OPTION_FLAG_HIDDEN
#define G_OPTION_FLAG_IN_MAIN C_OPTION_FLAG_IN_MAIN
#define G_OPTION_FLAG_REVERSE C_OPTION_FLAG_REVERSE
#define G_OPTION_FLAG_FILENAME C_OPTION_FLAG_FILENAME
#define G_OPTION_FLAG_OPTIONAL_ARG C_OPTION_FLAG_OPTIONAL_ARG
#define G_OPTION_FLAG_NOALIAS C_OPTION_FLAG_NOALIAS
#define G_OPTION_FLAG_DEPRECATED C_OPTION_FLAG_DEPRECATED
#define G_OPTION_REMAINING C_OPTION_REMAINING
#define G_OPTION_ARG_NONE C_OPTION_ARG_NONE
#define G_OPTION_ARG_STRING C_OPTION_ARG_STRING
#define G_OPTION_ARG_INT64 C_OPTION_ARG_INT64
#define G_OPTION_ARG_CALLBACK C_OPTION_ARG_STRING
#define G_OPTION_ARG_FILENAME C_OPTION_ARG_STRING
#define G_OPTION_ARG_STRING_ARRAY C_OPTION_ARG_STRING_ARRAY
#define G_OPTION_ARG_FILENAME_ARRAY C_OPTION_ARG_STRING_ARRAY
#define G_OPTION_ARG_DOUBLE C_OPTION_ARG_DOUBLE
#define G_OPTION_ARG_INT C_OPTION_ARG_INT32

#define G_URI_FLAGS_NONE C_URI_FLAGS_NONE
#define G_URI_FLAGS_ENCODED C_URI_FLAGS_ENCODED
#define G_URI_FLAGS_NON_DNS C_URI_FLAGS_NON_DNS
#define G_URI_FLAGS_ENCODED_PATH C_URI_FLAGS_ENCODED_PATH
#define G_URI_FLAGS_ENCODED_QUERY C_URI_FLAGS_ENCODED_QUERY
#define G_URI_ERROR_FAILED C_URI_ERROR_FAILED
#define G_URI_ERROR_BAD_SCHEME C_URI_ERROR_BAD_SCHEME
#define G_URI_ERROR_BAD_HOST C_URI_ERROR_BAD_HOST
#define G_URI_ERROR_BAD_PORT C_URI_ERROR_BAD_PORT
#define G_URI_ERROR_BAD_USER C_URI_ERROR_BAD_USER
#define G_URI_ERROR_BAD_PASSWORD C_URI_ERROR_BAD_PASSWORD
#define G_URI_ERROR_BAD_QUERY C_URI_ERROR_BAD_QUERY
#define G_URI_ERROR_BAD_FRAGMENT C_URI_ERROR_BAD_FRAGMENT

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

static inline gchar* g_ascii_strdown (const gchar* str, gssize len)
{
    gchar* result;
    gsize  index;

    if (len < 0)
        return c_str_ascii_down (str);
    result = c_strndup (str, (gsize)len);
    if (result == NULL)
        return NULL;
    for (index = 0; index < (gsize)len; ++index)
        result[index] = (gchar)c_ascii_tolower (result[index]);
    return result;
}

static inline gchar* g_ascii_strup (const gchar* str, gssize len)
{
    gchar* result;
    gsize  index;

    if (len < 0)
        return c_str_ascii_up (str);
    result = c_strndup (str, (gsize)len);
    if (result == NULL)
        return NULL;
    for (index = 0; index < (gsize)len; ++index)
        result[index] = (gchar)c_ascii_toupper (result[index]);
    return result;
}

#define g_strjoinv c_strjoinv
#define g_strconcat c_strconcat
#define g_strdupv c_strdupv
#define g_strfreev c_strfreev
#define g_strv_length c_strv_length
#define g_strv_contains c_strv_contains
#define g_strv_equal c_strv_equal
#define g_str_hash c_str_hash
#define g_str_equal c_str_equal

static inline gchar** g_strsplit (const gchar* string, const gchar* delimiter, gint maxTokens)
{
    gsize count;

    return c_str_split (string, delimiter, maxTokens < 1 ? 0 : (gsize)maxTokens, &count);
}

static inline gchar** g_strsplit_set (const gchar* string, const gchar* delimiters, gint maxTokens)
{
    gsize count;

    return c_str_split_set (string, delimiters, maxTokens < 1 ? 0 : (gsize)maxTokens, &count);
}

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

static inline gint g_close (gint fd, GError** error)
{
    (void)error;
    return c_close (fd);
}

static inline gint g_file_open_tmp (const gchar* tmpl, gchar** nameUsed, GError** error)
{
    gint fd = -1;

    (void)error;
    return c_file_open_temp_template (tmpl == NULL ? "clib-XXXXXX" : tmpl, nameUsed, &fd) == 0 ? fd : -1;
}

static inline gboolean g_file_get_contents (const gchar* filename, gchar** contents, gsize* length, GError** error)
{
    void*  data = NULL;
    size_t size = 0;
    gchar* result;

    (void)error;
    if (contents == NULL)
        return FALSE;
    if (c_file_get_contents (filename, &data, &size) != 0)
        return FALSE;
    if (size == (size_t)-1) {
        c_free (data);
        errno = EOVERFLOW;
        return FALSE;
    }
    result = (gchar*)c_malloc (size + 1u);
    if (result == NULL) {
        c_free (data);
        return FALSE;
    }
    if (size != 0)
        memcpy (result, data, size);
    result[size] = '\0';
    c_free (data);
    *contents = result;
    if (length != NULL)
        *length = size;
    return TRUE;
}

static inline gboolean g_file_set_contents (const gchar* filename, const gchar* contents, gssize length, GError** error)
{
    (void)error;
    if (length < -1)
        return FALSE;
    if (contents == NULL && length < 0)
        return FALSE;
    return c_file_set_contents (filename, contents, length < 0 ? strlen (contents) : (gsize)length) == 0;
}

static inline gsize g_option_entry_count (const GOptionEntry* entries)
{
    gsize count = 0;

    if (entries == NULL)
        return 0;
    while (entries[count].longName != NULL)
        ++count;
    return count;
}

static inline COptionEntry* g_option_entries_to_c (const GOptionEntry* entries, gsize* count)
{
    COptionEntry* result;
    gsize         entryCount;
    gsize         index;

    if (count == NULL)
        return NULL;
    entryCount = g_option_entry_count (entries);
    *count = entryCount;
    if (entryCount == 0)
        return NULL;
    result = (COptionEntry*)c_calloc_array (entryCount, sizeof (*result));
    if (result == NULL)
        return NULL;
    for (index = 0; index < entryCount; ++index) {
        result[index].longName = entries[index].longName;
        result[index].shortName = entries[index].shortName;
        result[index].arg = (COptionArg)entries[index].arg;
        result[index].target = entries[index].argData;
        result[index].flags = entries[index].flags;
        result[index].description = entries[index].description;
        result[index].argDescription = entries[index].argDescription;
    }
    return result;
}

#define g_option_context_new c_option_context_new
#define g_option_context_free c_option_context_free
#define g_option_context_get_summary c_option_context_get_summary
#define g_option_context_get_description c_option_context_get_description
#define g_option_context_get_ignore_unknown_options c_option_context_get_ignore_unknown_options
#define g_option_context_get_strict_posix c_option_context_get_strict_posix
#define g_option_error_quark c_option_error_quark

static inline gboolean g_option_context_add_main_entries (GOptionContext* context, const GOptionEntry* entries,
                                                          const gchar* translationDomain)
{
    COptionEntry* converted;
    gsize         count = 0;
    int           result;

    (void)translationDomain;
    converted = g_option_entries_to_c (entries, &count);
    result = c_option_context_add_entries (context, converted, count);
    c_free (converted);
    return result == 0;
}

static inline gboolean g_option_context_set_description (GOptionContext* context, const gchar* description)
{
    return c_option_context_set_description (context, description) == 0;
}

static inline gboolean g_option_context_set_ignore_unknown_options (GOptionContext* context, gboolean ignoreUnknown)
{
    return c_option_context_set_ignore_unknown_options (context, ignoreUnknown) == 0;
}

static inline gboolean g_option_context_set_strict_posix (GOptionContext* context, gboolean strictPosix)
{
    return c_option_context_set_strict_posix (context, strictPosix) == 0;
}

static inline gboolean g_option_context_set_translate_func (GOptionContext* context, GTranslateFunc func,
                                                            gpointer data, GDestroyNotify destroyNotify)
{
    (void)destroyNotify;
    return c_option_context_set_translate_func (context, func, data) == 0;
}

static inline gboolean g_option_context_parse (GOptionContext* context, gint* argc, gchar*** argv, GError** error)
{
    (void)error;
    return c_option_context_parse (context, argc, argv, false) == 0;
}

static inline gboolean g_option_context_parse_strv (GOptionContext* context, gchar*** argv, GError** error)
{
    (void)error;
    return c_option_context_parse_strv (context, argv) == 0;
}

static inline gchar* g_option_context_get_help (GOptionContext* context, gboolean mainHelp, GOptionGroup* group)
{
    gchar* help = NULL;

    (void)mainHelp;
    (void)group;
    return c_option_context_get_help (context, &help) == 0 ? help : NULL;
}

static inline GOptionGroup* g_option_group_new (const gchar* name, const gchar* description,
                                                const gchar* helpDescription, gpointer userData,
                                                GDestroyNotify destroy)
{
    (void)name;
    (void)helpDescription;
    (void)userData;
    (void)destroy;
    return c_option_group_new (description);
}

static inline gboolean g_option_group_add_entries (GOptionGroup* group, const GOptionEntry* entries)
{
    COptionEntry* converted;
    gsize         count = 0;
    int           result;

    converted = g_option_entries_to_c (entries, &count);
    result = c_option_group_add_entries (group, converted, count);
    c_free (converted);
    return result == 0;
}

static inline gboolean g_option_context_add_group (GOptionContext* context, GOptionGroup* group)
{
    return c_option_context_add_option_group (context, group) == 0;
}

static inline gboolean g_option_context_set_main_group (GOptionContext* context, GOptionGroup* group)
{
    return c_option_context_set_main_group (context, group) == 0;
}

#define g_option_group_free c_option_group_free
#define g_option_group_get_title c_option_group_get_title

static inline GUri* g_uri_parse (const gchar* uriString, GUriFlags flags, GError** error)
{
    size_t errorOffset;

    (void)error;
    (void)flags;
    return c_uri_object_new (c_string_view_from_cstr (uriString), &errorOffset);
}

#define g_uri_ref c_uri_object_ref
#define g_uri_unref c_uri_object_unref
#define g_uri_error_quark c_uri_error_quark

static inline gchar* g_uri_to_string (GUri* uri)
{
    gchar* result = NULL;
    size_t size;

    return c_uri_object_to_string (uri, &result, &size) == 0 ? result : NULL;
}

static inline GUri* g_uri_parse_relative (GUri* baseUri, const gchar* uriRef, GUriFlags flags, GError** error)
{
    size_t errorOffset;

    (void)error;
    (void)flags;
    return c_uri_object_resolve (baseUri, c_string_view_from_cstr (uriRef), &errorOffset);
}

static inline gchar* g_uri_resolve_relative (const gchar* baseUriString, const gchar* uriRef, GUriFlags flags,
                                             GError** error)
{
    gchar* result = NULL;
    size_t size;
    size_t errorOffset;

    (void)error;
    (void)flags;
    return c_uri_resolve_relative_to_string (c_string_view_from_cstr (baseUriString), c_string_view_from_cstr (uriRef),
                                             &result, &size, &errorOffset) == 0
               ? result
               : NULL;
}

static inline const gchar* g_uri_get_host (GUri* uri)
{
    static gchar* gsCompatUriHost;
    size_t        size;

    c_free (gsCompatUriHost);
    gsCompatUriHost = NULL;
    return c_uri_object_dup_host (uri, &gsCompatUriHost, &size) == 0 ? gsCompatUriHost : NULL;
}

static inline const gchar* g_uri_get_path (GUri* uri)
{
    static gchar* gsCompatUriPath;
    size_t        size;

    c_free (gsCompatUriPath);
    gsCompatUriPath = NULL;
    return c_uri_object_dup_component (uri, C_URI_COMPONENT_PATH, &gsCompatUriPath, &size) == 0 ? gsCompatUriPath
                                                                                                : NULL;
}

static inline gchar* g_uri_escape_string (const gchar* unescaped, const gchar* reservedCharsAllowed,
                                          gboolean allowUtf8)
{
    gchar* result = NULL;
    size_t size;

    (void)reservedCharsAllowed;
    (void)allowUtf8;
    return c_uri_escape_string (c_string_view_from_cstr (unescaped), &result, &size) == 0 ? result : NULL;
}

static inline gchar* g_uri_unescape_string (const gchar* escaped, const gchar* illegalCharacters)
{
    gchar* result = NULL;
    size_t size;

    (void)illegalCharacters;
    return c_uri_unescape_string (c_string_view_from_cstr (escaped), &result, &size) == 0 ? result : NULL;
}

static inline gboolean g_uri_split (const gchar* uriRef, GUriFlags flags, gchar** scheme, gchar** userinfo,
                                    gchar** host, gint* port, gchar** path, gchar** query, gchar** fragment,
                                    GError** error)
{
    (void)error;
    return c_uri_split (c_string_view_from_cstr (uriRef), flags, scheme, userinfo, host, port, path, query, fragment,
                        NULL) == 0;
}

static inline gchar* g_uri_join (GUriFlags flags, const gchar* scheme, const gchar* userinfo, const gchar* host,
                                 gint port, const gchar* path, const gchar* query, const gchar* fragment)
{
    gchar* result = NULL;
    size_t size;

    return c_uri_join_to_string (flags, c_string_view_from_cstr (scheme), c_string_view_from_cstr (userinfo),
                                 c_string_view_from_cstr (host), port, c_string_view_from_cstr (path),
                                 c_string_view_from_cstr (query), c_string_view_from_cstr (fragment), &result,
                                 &size) == 0
               ? result
               : NULL;
}

#define g_array_ref c_array_ref
#define g_array_unref c_array_unref
#define g_array_get_element_size c_array_element_size
#define g_array_binary_search c_array_binary_search
#define g_array_sized_new(zero_terminated, clear, element_size, reserved_size)                                        \
    c_array_new_capacity ((element_size), (reserved_size), NULL)
#define g_array_new(zero_terminated, clear, element_size) c_array_new_full ((zero_terminated), (element_size), NULL)
#define g_array_append_vals(array, data, len) c_array_append ((array), (data), (len))
#define g_array_append_val(array, value) c_array_append ((array), &(value), 1)
#define g_array_insert_vals(array, index, data, len) c_array_insert ((array), (index), (data), (len))
#define g_array_insert_val(array, index, value) c_array_insert ((array), (index), &(value), 1)
#define g_array_prepend_vals(array, data, len) c_array_prepend ((array), (data), (len))
#define g_array_prepend_val(array, value) c_array_prepend ((array), &(value), 1)
#define g_array_index(array, type, index) (((type*)c_array_data_mutable (array))[index])
#define g_array_remove_index c_array_remove
#define g_array_remove_index_fast c_array_remove_fast
#define g_array_set_size c_array_resize

#define g_ptr_array_ref c_pointer_array_ref
#define g_ptr_array_unref c_pointer_array_unref
#define g_ptr_array_new() c_pointer_array_new (NULL)
#define g_ptr_array_new_with_free_func c_pointer_array_new
#define g_ptr_array_sized_new(capacity) c_pointer_array_new_capacity ((capacity), NULL)
#define g_ptr_array_add c_pointer_array_append
#define g_ptr_array_insert c_pointer_array_insert
#define g_ptr_array_index(array, index) c_pointer_array_get ((array), (index))
#define g_ptr_array_find c_pointer_array_find
#define g_ptr_array_find_with_equal_func c_pointer_array_find_with
#define g_ptr_array_extend c_pointer_array_extend
#define g_ptr_array_extend_and_steal c_pointer_array_extend_take
#define g_ptr_array_copy c_pointer_array_copy

#define g_byte_array_ref c_byte_array_ref
#define g_byte_array_unref c_byte_array_unref
#define g_byte_array_new c_byte_array_new
#define g_byte_array_sized_new c_byte_array_new_capacity
#define g_byte_array_copy c_byte_array_copy
#define g_byte_array_append c_byte_array_append
#define g_byte_array_prepend c_byte_array_prepend
#define g_byte_array_remove_index c_byte_array_remove
#define g_byte_array_remove_index_fast c_byte_array_remove_fast
#define g_byte_array_remove_range c_byte_array_remove_range
#define g_byte_array_set_size c_byte_array_resize
#define g_byte_array_steal c_byte_array_steal
#define g_byte_array_free_to_bytes c_byte_array_to_bytes

static inline GList* g_list_alloc (void)
{
    return c_list_new (NULL);
}

static inline GList* g_list_append (GList* list, gpointer data)
{
    GList* result = list == NULL ? c_list_new (NULL) : list;

    if (result == NULL || c_list_push_back (result, data) != 0) {
        if (list == NULL)
            c_list_free (result);
        return NULL;
    }
    return result;
}

static inline GList* g_list_prepend (GList* list, gpointer data)
{
    GList* result = list == NULL ? c_list_new (NULL) : list;

    if (result == NULL || c_list_push_front (result, data) != 0) {
        if (list == NULL)
            c_list_free (result);
        return NULL;
    }
    return result;
}

#define g_list_free c_list_free
#define g_list_length c_list_size
#define g_list_first c_list_front_node
#define g_list_last c_list_back_node
#define g_list_next c_list_node_next
#define g_list_previous c_list_node_previous
#define g_list_node_data c_list_node_data
#define g_list_remove c_list_remove
#define g_list_reverse c_list_reverse
#define g_list_foreach c_list_foreach

static inline gpointer g_list_nth_data (GList* list, guint n)
{
    GListNode* node = c_list_front_node (list);
    guint      index;

    for (index = 0; node != NULL && index < n; ++index)
        node = c_list_node_next (node);
    return node == NULL ? NULL : c_list_node_data (node);
}

static inline GSList* g_slist_append (GSList* list, gpointer data)
{
    GSList* result = list == NULL ? c_slist_new (NULL) : list;

    if (result == NULL || c_slist_push_back (result, data) != 0) {
        if (list == NULL)
            c_slist_free (result);
        return NULL;
    }
    return result;
}

static inline GSList* g_slist_prepend (GSList* list, gpointer data)
{
    GSList* result = list == NULL ? c_slist_new (NULL) : list;

    if (result == NULL || c_slist_push_front (result, data) != 0) {
        if (list == NULL)
            c_slist_free (result);
        return NULL;
    }
    return result;
}

#define g_slist_free c_slist_free
#define g_slist_length c_slist_size
#define g_slist_first c_slist_front_node
#define g_slist_next c_slist_node_next
#define g_slist_node_data c_slist_node_data
#define g_slist_remove c_slist_remove
#define g_slist_reverse c_slist_reverse
#define g_slist_foreach c_slist_foreach
#define g_slist_nth_data c_slist_nth_data

#define g_queue_new() c_queue_new (NULL)
#define g_queue_free c_queue_free
#define g_queue_clear c_queue_clear
#define g_queue_get_length c_queue_size
#define g_queue_is_empty c_queue_is_empty
#define g_queue_push_head c_queue_push_front
#define g_queue_push_tail c_queue_push_back
#define g_queue_push_nth c_queue_push_at
#define g_queue_peek_head c_queue_peek_front
#define g_queue_peek_tail c_queue_peek_back
#define g_queue_peek_nth c_queue_peek_at
#define g_queue_pop_head c_queue_pop_front
#define g_queue_pop_tail c_queue_pop_back
#define g_queue_pop_nth c_queue_pop_at
#define g_queue_remove c_queue_remove
#define g_queue_remove_all c_queue_remove_all
#define g_queue_reverse c_queue_reverse

#define g_sequence_new c_sequence_new
#define g_sequence_free c_sequence_free
#define g_sequence_get_length c_sequence_size
#define g_sequence_remove c_sequence_iterator_remove
#define g_sequence_move c_sequence_iterator_move_to
#define g_sequence_swap c_sequence_iterator_swap
#define g_sequence_iter_free c_sequence_iterator_free

static inline GSequenceIter* g_sequence_append (GSequence* sequence, gpointer data)
{
    GSequenceIter* iterator;
    void*          ignored = NULL;
    gboolean       hasEntry = FALSE;

    if (c_sequence_append (sequence, data) != 0)
        return NULL;
    iterator = c_sequence_iterator_new (sequence);
    if (iterator == NULL)
        return NULL;
    if (c_sequence_iterator_last (iterator, &ignored, &hasEntry) != 0 || !hasEntry) {
        c_sequence_iterator_free (iterator);
        return NULL;
    }
    return iterator;
}

static inline GSequenceIter* g_sequence_prepend (GSequence* sequence, gpointer data)
{
    GSequenceIter* iterator;
    void*          ignored = NULL;
    gboolean       hasEntry = FALSE;

    if (c_sequence_prepend (sequence, data) != 0)
        return NULL;
    iterator = c_sequence_iterator_new (sequence);
    if (iterator == NULL)
        return NULL;
    if (c_sequence_iterator_first (iterator, &ignored, &hasEntry) != 0 || !hasEntry) {
        c_sequence_iterator_free (iterator);
        return NULL;
    }
    return iterator;
}

static inline GSequenceIter* g_sequence_get_begin_iter (GSequence* sequence)
{
    GSequenceIter* iterator = c_sequence_iterator_new (sequence);
    void*          ignored = NULL;
    gboolean       hasEntry = FALSE;

    if (iterator == NULL)
        return NULL;
    if (c_sequence_iterator_first (iterator, &ignored, &hasEntry) != 0 || !hasEntry) {
        c_sequence_iterator_free (iterator);
        return NULL;
    }
    return iterator;
}

static inline gpointer g_sequence_get (GSequenceIter* iterator)
{
    gpointer value = NULL;

    return c_sequence_iterator_get (iterator, &value) == 0 ? value : NULL;
}

static inline GSequenceIter* g_sequence_iter_next (GSequenceIter* iterator)
{
    void*    ignored = NULL;
    gboolean hasEntry = FALSE;

    return c_sequence_iterator_next (iterator, &ignored, &hasEntry) == 0 && hasEntry ? iterator : NULL;
}

static inline GSequenceIter* g_sequence_iter_prev (GSequenceIter* iterator)
{
    void*    ignored = NULL;
    gboolean hasEntry = FALSE;

    return c_sequence_iterator_previous (iterator, &ignored, &hasEntry) == 0 && hasEntry ? iterator : NULL;
}

static inline gint g_sequence_iter_compare (GSequenceIter* left, GSequenceIter* right)
{
    int order = 0;

    return c_sequence_iterator_compare (left, right, &order) == 0 ? order : 0;
}

static inline gint g_sequence_iter_get_position (GSequenceIter* iterator)
{
    size_t position = 0;

    return c_sequence_iterator_position (iterator, &position) == 0 ? (gint)position : -1;
}

static inline GTree* g_tree_new (GCompareFunc compare)
{
    return c_tree_new (compare, NULL, NULL);
}

static inline gboolean g_tree_insert (GTree* tree, gpointer key, gpointer value)
{
    return c_tree_insert (tree, key, value, NULL) == 0;
}

static inline gboolean g_tree_replace (GTree* tree, gpointer key, gpointer value)
{
    return c_tree_replace (tree, key, value, NULL) == 0;
}

#define g_tree_ref c_tree_ref
#define g_tree_unref c_tree_unref
#define g_tree_destroy c_tree_unref
#define g_tree_nnodes c_tree_size
#define g_tree_height c_tree_height
#define g_tree_remove c_tree_remove
#define g_tree_steal c_tree_steal
#define g_tree_lookup_extended c_tree_lookup
#define g_tree_lookup_node c_tree_lookup_node
#define g_tree_node_first c_tree_node_first
#define g_tree_node_last c_tree_node_last
#define g_tree_node_next c_tree_node_next
#define g_tree_node_previous c_tree_node_previous
#define g_tree_node_key c_tree_node_key
#define g_tree_node_value c_tree_node_value

#define g_hash_table_new(hash, equal) c_hash_table_new ((hash), (equal), NULL, NULL)
#define g_hash_table_new_full c_hash_table_new
#define g_hash_table_insert c_hash_table_insert
#define g_hash_table_replace c_hash_table_replace
#define g_hash_table_remove c_hash_table_remove
#define g_hash_table_lookup c_hash_table_lookup
#define g_hash_table_lookup_extended c_hash_table_lookup_extended
#define g_hash_table_ref c_hash_table_ref
#define g_hash_table_unref c_hash_table_unref
#define g_hash_table_destroy c_hash_table_unref
#define g_hash_table_size c_hash_table_size
#define g_hash_table_contains c_hash_table_contains
#define g_hash_table_find c_hash_table_find
#define g_hash_table_remove_all c_hash_table_remove_all
#define g_hash_table_steal_all c_hash_table_steal_all
#define g_hash_table_foreach c_hash_table_foreach
#define g_hash_table_foreach_remove c_hash_table_foreach_remove
#define g_hash_table_foreach_steal c_hash_table_foreach_steal
static inline void g_hash_table_iter_init (GHashTableIter* iter, GHashTable* table)
{
    if (iter != NULL)
        iter->impl = c_hash_iterator_new (table);
}

static inline gboolean g_hash_table_iter_next (GHashTableIter* iter, gpointer* key, gpointer* value)
{
    gboolean hasEntry = FALSE;

    if (iter == NULL || iter->impl == NULL)
        return FALSE;
    return c_hash_iterator_next (iter->impl, key, value, &hasEntry) == 0 && hasEntry;
}

static inline void g_hash_table_iter_remove (GHashTableIter* iter)
{
    if (iter != NULL && iter->impl != NULL)
        (void)c_hash_iterator_remove (iter->impl);
}

static inline void g_hash_table_iter_replace (GHashTableIter* iter, gpointer value)
{
    if (iter != NULL && iter->impl != NULL)
        (void)c_hash_iterator_replace (iter->impl, value);
}

static inline void g_hash_table_iter_steal (GHashTableIter* iter)
{
    if (iter != NULL && iter->impl != NULL)
        (void)c_hash_iterator_steal (iter->impl, NULL, NULL);
}

#define g_main_context_new c_context_new
#define g_main_context_ref c_context_ref
#define g_main_context_unref c_context_unref
#define g_main_context_default c_context_default
#define g_main_context_ref_thread_default c_context_ref_thread_default
#define g_main_context_iteration c_context_iteration
#define g_main_context_pending c_context_pending
#define g_main_context_acquire c_context_acquire
#define g_main_context_release c_context_release
#define g_main_context_is_owner c_context_is_owner
#define g_main_context_wakeup c_context_wakeup
#define g_main_context_get_thread_default c_context_get_thread_default
#define g_main_context_push_thread_default c_context_push_thread_default
#define g_main_context_pop_thread_default c_context_pop_thread_default
#define g_main_depth c_context_depth
#define g_source_ref c_source_ref
#define g_source_unref c_source_unref
#define g_source_destroy c_source_destroy
#define g_source_get_id c_source_get_id
#define g_source_remove c_source_remove
#define g_source_set_name c_source_set_name
#define g_source_set_static_name c_source_set_static_name
#define g_source_get_name c_source_get_name
#define g_source_set_priority c_source_set_priority
#define g_source_get_priority c_source_get_priority
#define g_source_get_context c_source_get_context
#define g_source_get_can_recurse c_source_get_can_recurse
#define g_source_set_can_recurse c_source_set_can_recurse
#define g_source_get_ready_time c_source_get_ready_time
#define g_source_set_ready_time c_source_set_ready_time
#define g_source_get_time c_source_get_time
#define g_source_set_dispose_function c_source_set_dispose_function
#define g_source_add_poll c_source_add_poll
#define g_source_remove_poll c_source_remove_poll
#define g_source_add_unix_fd c_source_add_unix_fd
#define g_source_modify_unix_fd c_source_modify_unix_fd
#define g_source_query_unix_fd c_source_query_unix_fd
#define g_source_remove_unix_fd c_source_remove_unix_fd
#define g_source_add_child_source c_source_add_child_source
#define g_source_remove_child_source c_source_remove_child_source
#define g_idle_add c_idle_add
#define g_idle_add_once c_idle_add_once
#define g_idle_add_full c_idle_add_full
#define g_timeout_add c_timeout_add
#define g_timeout_add_seconds c_timeout_add_seconds
#define g_timeout_add_full c_timeout_add_full

static inline GSource* g_idle_source_new (GMainContext* context, GSourceFunc func, gpointer data)
{
    return c_source_new_idle (context, func, data);
}

static inline GSource* g_timeout_source_new (GMainContext* context, guint interval, GSourceFunc func, gpointer data)
{
    return c_source_new_timeout (context, interval, func, data);
}

#define g_io_channel_unref c_channel_close
#define g_io_channel_get_encoding c_channel_get_encoding
#define g_io_channel_set_encoding c_channel_set_encoding
#define g_io_channel_set_buffer_size(channel, size) c_channel_set_buffering ((channel), C_CHANNEL_BUFFER_FULL, (size))
#define g_io_channel_unix_get_fd c_channel_get_poll_handle
#define g_io_create_watch c_channel_watch

static inline GQuark g_io_channel_error_quark (void)
{
    return c_quark_from_static_string ("g-io-channel-error-quark");
}

static inline GIOError g_io_channel_error_from_errno (gint errorNumber)
{
#ifdef EFBIG
    if (errorNumber == EFBIG)
        return G_IO_CHANNEL_ERROR_FBIG;
#endif
    if (errorNumber == EINVAL)
        return G_IO_CHANNEL_ERROR_INVAL;
#ifdef EISDIR
    if (errorNumber == EISDIR)
        return G_IO_CHANNEL_ERROR_ISDIR;
#endif
#ifdef ENOSPC
    if (errorNumber == ENOSPC)
        return G_IO_CHANNEL_ERROR_NOSPC;
#endif
#ifdef ENXIO
    if (errorNumber == ENXIO)
        return G_IO_CHANNEL_ERROR_NXIO;
#endif
#ifdef EOVERFLOW
    if (errorNumber == EOVERFLOW)
        return G_IO_CHANNEL_ERROR_OVERFLOW;
#endif
#ifdef EPIPE
    if (errorNumber == EPIPE)
        return G_IO_CHANNEL_ERROR_PIPE;
#endif
    return errorNumber == EIO ? G_IO_CHANNEL_ERROR_IO : G_IO_CHANNEL_ERROR_FAILED;
}

static inline GIOStatus g_io_channel_status_from_result (GIOChannel* channel, int result, gsize transferred)
{
    if (result != 0)
        return G_IO_STATUS_ERROR;
    return transferred == 0 && c_channel_eof (channel) ? G_IO_STATUS_EOF : G_IO_STATUS_NORMAL;
}

static inline GIOStatus g_io_channel_read_chars (GIOChannel* channel, gchar* buffer, gsize count, gsize* bytesRead,
                                                 GError** error)
{
    gsize transferred = 0;
    int   result;

    (void)error;
    result = c_channel_read (channel, buffer, count, &transferred);
    if (bytesRead != NULL)
        *bytesRead = transferred;
    return g_io_channel_status_from_result (channel, result, transferred);
}

static inline GIOStatus g_io_channel_write_chars (GIOChannel* channel, const gchar* buffer, gssize count,
                                                  gsize* bytesWritten, GError** error)
{
    gsize transferred = 0;
    int   result;

    (void)error;
    if (count < -1)
        return G_IO_STATUS_ERROR;
    result = c_channel_write (channel, buffer, count < 0 ? strlen (buffer) : (gsize)count, &transferred);
    if (bytesWritten != NULL)
        *bytesWritten = transferred;
    return result == 0 ? G_IO_STATUS_NORMAL : G_IO_STATUS_ERROR;
}

static inline GIOStatus g_io_channel_flush (GIOChannel* channel, GError** error)
{
    (void)error;
    return c_channel_flush (channel) == 0 ? G_IO_STATUS_NORMAL : G_IO_STATUS_ERROR;
}

static inline GIOStatus g_io_channel_read_line (GIOChannel* channel, gchar** strReturn, gsize* length,
                                                gsize* terminatorPos, GError** error)
{
    int result;

    (void)terminatorPos;
    (void)error;
    result = c_channel_read_line (channel, strReturn, length);
    return result == 0 ? G_IO_STATUS_NORMAL : errno == ENOENT ? G_IO_STATUS_EOF : G_IO_STATUS_ERROR;
}

static inline GIOStatus g_io_channel_read_to_end (GIOChannel* channel, gchar** strReturn, gsize* length, GError** error)
{
    (void)error;
    return c_channel_read_to_end (channel, strReturn, length) == 0 ? G_IO_STATUS_NORMAL : G_IO_STATUS_ERROR;
}

static inline gsize g_io_channel_get_buffer_size (GIOChannel* channel)
{
    CChannelBufferMode mode;
    size_t             size = 0;

    return c_channel_get_buffering (channel, &mode, &size) == 0 ? size : 0;
}

static inline int g_io_channel_set_buffered (GIOChannel* channel, gboolean buffered)
{
    return c_channel_set_buffering (channel, buffered ? C_CHANNEL_BUFFER_FULL : C_CHANNEL_BUFFER_NONE, 0);
}

static inline int g_io_channel_get_buffered (GIOChannel* channel, gboolean* buffered)
{
    CChannelBufferMode mode;
    size_t             size;

    if (buffered == NULL)
        return -1;
    if (c_channel_get_buffering (channel, &mode, &size) != 0)
        return -1;
    *buffered = mode != C_CHANNEL_BUFFER_NONE;
    return 0;
}

static inline GIOChannel* g_io_channel_new_file (const gchar* path, const gchar* mode)
{
    if (mode == NULL || mode[0] == '\0')
        return NULL;
    if (mode[0] == 'r' && mode[1] == '+')
        return c_channel_open (path, C_CHANNEL_READ_WRITE);
    if (mode[0] == 'r')
        return c_channel_open (path, C_CHANNEL_READ);
    if (mode[0] == 'w')
        return c_channel_open (path, C_CHANNEL_WRITE);
    if (mode[0] == 'a')
        return c_channel_open (path, C_CHANNEL_APPEND);
    return NULL;
}

static inline GIOChannel* g_io_channel_unix_new (int fd)
{
    return c_channel_open_fd (fd, C_CHANNEL_READ_WRITE);
}

#define G_VARIANT_CLASS_BOOLEAN C_VARIANT_CLASS_BOOLEAN
#define G_VARIANT_CLASS_BYTE C_VARIANT_CLASS_BYTE
#define G_VARIANT_CLASS_INT16 C_VARIANT_CLASS_INT16
#define G_VARIANT_CLASS_UINT16 C_VARIANT_CLASS_UINT16
#define G_VARIANT_CLASS_INT32 C_VARIANT_CLASS_INT32
#define G_VARIANT_CLASS_UINT32 C_VARIANT_CLASS_UINT32
#define G_VARIANT_CLASS_INT64 C_VARIANT_CLASS_INT64
#define G_VARIANT_CLASS_UINT64 C_VARIANT_CLASS_UINT64
#define G_VARIANT_CLASS_DOUBLE C_VARIANT_CLASS_DOUBLE
#define G_VARIANT_CLASS_STRING C_VARIANT_CLASS_STRING
#define G_VARIANT_CLASS_OBJECT_PATH C_VARIANT_CLASS_OBJECT_PATH
#define G_VARIANT_CLASS_SIGNATURE C_VARIANT_CLASS_SIGNATURE
#define G_VARIANT_CLASS_VARIANT C_VARIANT_CLASS_VARIANT
#define G_VARIANT_CLASS_MAYBE C_VARIANT_CLASS_MAYBE
#define G_VARIANT_CLASS_ARRAY C_VARIANT_CLASS_ARRAY
#define G_VARIANT_CLASS_TUPLE C_VARIANT_CLASS_TUPLE
#define G_VARIANT_CLASS_DICT_ENTRY C_VARIANT_CLASS_DICT_ENTRY
#define g_variant_new_boolean c_variant_new_boolean
#define g_variant_new_byte c_variant_new_byte
#define g_variant_new_int16 c_variant_new_int16
#define g_variant_new_uint16 c_variant_new_uint16
#define g_variant_new_int32 c_variant_new_int32
#define g_variant_new_uint32 c_variant_new_uint32
#define g_variant_new_int64 c_variant_new_int64
#define g_variant_new_uint64 c_variant_new_uint64
#define g_variant_new_handle c_variant_new_handle
#define g_variant_new_double c_variant_new_double
#define g_variant_new_string(s) c_variant_new_string (c_string_view_from_cstr (s))
#define g_variant_new_object_path(s) c_variant_new_object_path (c_string_view_from_cstr (s))
#define g_variant_new_signature(s) c_variant_new_signature (c_string_view_from_cstr (s))
#define g_variant_new_format c_variant_new_format
#define g_variant_get_format c_variant_get_format
#define g_variant_ref c_variant_ref
#define g_variant_unref c_variant_unref
#define g_variant_classify c_variant_classify
#define g_variant_is_of_type c_variant_is_of_type
#define g_variant_check_format_string c_variant_check_format_string
#define g_variant_get_data c_variant_get_data
#define g_variant_is_normal_form c_variant_is_normal_form
#define g_variant_get_normal_form c_variant_get_normal_form
#define g_variant_byteswap c_variant_byteswap
#define g_variant_new_parsed c_variant_new_parsed
#define g_variant_dup_string c_variant_dup_string
#define g_variant_dup_object_path c_variant_dup_object_path
#define g_variant_dup_signature c_variant_dup_signature
#define g_variant_get_boolean(variant, value) (c_variant_get_boolean ((variant), (value)) == 0)
#define g_variant_get_byte(variant, value) (c_variant_get_byte ((variant), (value)) == 0)
#define g_variant_get_int16(variant, value) (c_variant_get_int16 ((variant), (value)) == 0)
#define g_variant_get_uint16(variant, value) (c_variant_get_uint16 ((variant), (value)) == 0)
#define g_variant_get_int32(variant, value) (c_variant_get_int32 ((variant), (value)) == 0)
#define g_variant_get_uint32(variant, value) (c_variant_get_uint32 ((variant), (value)) == 0)
#define g_variant_get_int64(variant, value) (c_variant_get_int64 ((variant), (value)) == 0)
#define g_variant_get_uint64(variant, value) (c_variant_get_uint64 ((variant), (value)) == 0)
#define g_variant_get_handle(variant, value) (c_variant_get_handle ((variant), (value)) == 0)
#define g_variant_get_double(variant, value) (c_variant_get_double ((variant), (value)) == 0)
#define g_bytes_unref c_bytes_unref
#define g_bytes_get_size c_bytes_size
#define g_bytes_get_data c_bytes_data
#define g_variant_builder_add_value c_variant_builder_add_value
#define g_variant_builder_end c_variant_builder_end
#define g_variant_builder_free c_variant_builder_free
#define g_variant_builder_open c_variant_builder_open
#define g_variant_builder_close c_variant_builder_close
#define g_variant_iter_free c_variant_iterator_free
#define g_variant_iter_copy c_variant_iterator_copy
#define g_variant_iter_n_children c_variant_iterator_n_children
#define g_variant_iter_next_value c_variant_iterator_next_value
#define g_variant_iter_next c_variant_iterator_next_format
#define g_variant_iter_loop c_variant_iterator_loop

static inline int g_variant_iter_init (GVariantIter** iterator, const GVariant* variant)
{
    return c_variant_iterator_init (iterator, variant);
}

static inline gsize g_variant_get_size (const GVariant* variant)
{
    gsize size = 0;

    return c_variant_get_size (variant, &size) == 0 ? size : 0;
}

static inline void g_variant_store (GVariant* variant, gpointer data)
{
    (void)c_variant_store (variant, data, (gsize)-1);
}

static inline GBytes* g_variant_get_data_as_bytes (GVariant* variant)
{
    GBytes* bytes = NULL;

    return c_variant_get_data_as_bytes (variant, &bytes) == 0 ? bytes : NULL;
}

static inline gchar* g_variant_print (const GVariant* variant, gboolean typeAnnotate)
{
    gchar* result = NULL;
    gsize  size;

    (void)typeAnnotate;
    return c_variant_print (variant, &result, &size) == 0 ? result : NULL;
}

static inline int g_variant_builder_add (GVariantBuilder* builder, const gchar* format, ...)
{
    va_list   arguments;
    GVariant* value;
    int       result;

    if (builder == NULL || format == NULL)
        return c_variant_builder_add_format (builder, format);
    va_start (arguments, format);
    value = c_variant_new_va (format, &arguments);
    va_end (arguments);
    if (value == NULL)
        return -1;
    result = c_variant_builder_add_value (builder, value);
    c_variant_unref (value);
    return result;
}

static inline int g_variant_builder_add_parsed (GVariantBuilder* builder, const gchar* format, ...)
{
    va_list   arguments;
    GVariant* value;
    int       result;

    if (builder == NULL || format == NULL)
        return c_variant_builder_add_parsed (builder, format);
    va_start (arguments, format);
    value = c_variant_new_parsed_va (format, &arguments);
    va_end (arguments);
    if (value == NULL)
        return -1;
    result = c_variant_builder_add_value (builder, value);
    c_variant_unref (value);
    return result;
}

static inline GVariant* g_variant_new_strv (const gchar* const* values, gssize length)
{
    return c_variant_new_string_array ((const char* const*)values,
                                       length < 0 ? c_strv_length ((const char* const*)values) : (gsize)length);
}

static inline GVariant* g_variant_new_objv (const gchar* const* values, gssize length)
{
    return c_variant_new_object_path_array ((const char* const*)values,
                                            length < 0 ? c_strv_length ((const char* const*)values) : (gsize)length);
}

static inline GVariant* g_variant_new_bytestring (const gchar* value)
{
    return c_variant_new_bytestring (c_string_view_from_cstr (value));
}

static inline gchar** g_variant_dup_strv (const GVariant* variant, gsize* length)
{
    gchar** values = NULL;

    return c_variant_dup_string_array (variant, &values, length) == 0 ? values : NULL;
}

static inline gchar** g_variant_dup_objv (const GVariant* variant, gsize* length)
{
    gchar** values = NULL;

    return c_variant_dup_object_path_array (variant, &values, length) == 0 ? values : NULL;
}

static inline gchar* g_variant_dup_bytestring (const GVariant* variant, gsize* length)
{
    unsigned char* data = NULL;
    size_t         size = 0;
    gchar*         result;

    if (c_variant_dup_bytestring (variant, &data, &size) != 0)
        return NULL;
    if (size == (size_t)-1) {
        c_free (data);
        errno = EOVERFLOW;
        return NULL;
    }
    result = (gchar*)c_malloc (size + 1u);
    if (result == NULL) {
        c_free (data);
        return NULL;
    }
    if (size != 0)
        memcpy (result, data, size);
    result[size] = '\0';
    c_free (data);
    if (length != NULL)
        *length = size;
    return result;
}

static inline gchar* g_variant_get_type_string (const GVariant* variant)
{
    return c_variant_dup_type_signature (variant);
}

#define G_LOG_MASK_ERROR C_LOG_MASK_ERROR
#define G_LOG_MASK_CRITICAL C_LOG_MASK_CRITICAL
#define G_LOG_MASK_WARNING C_LOG_MASK_WARNING
#define G_LOG_MASK_MESSAGE C_LOG_MASK_MESSAGE
#define G_LOG_MASK_INFO C_LOG_MASK_INFO
#define G_LOG_MASK_DEBUG C_LOG_MASK_DEBUG
#define G_LOG_MASK_ALL C_LOG_MASK_ALL
#define g_log_set_always_fatal c_log_set_always_fatal
#define g_log_get_always_fatal c_log_get_always_fatal
#define g_log_set_writer_func c_log_set_writer
#define g_log_writer_default c_log_writer_default
#define g_log_structured c_log_structured
#define g_debug c_log_debug

#define g_test_init c_test_init
#define g_test_run c_test_run
#define g_test_add_func c_test_add_func
#define g_test_add_data_func c_test_add_data_func
#define g_test_message c_test_message
#define g_test_summary c_test_summary
#define g_test_bug_base c_test_bug_base
#define g_test_bug c_test_bug
#define g_test_expect_message c_test_expect_message
#define g_test_fail c_test_fail
#define g_test_skip c_test_skip
#define g_test_incomplete c_test_incomplete

C_END_EXTERN_C

#endif
