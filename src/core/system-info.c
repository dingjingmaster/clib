#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX hostname declaration. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "system-info.h"

#include "environment.h"
#include "file.h"
#include "internal/portability/wait.h"
#include "memory.h"
#include "path.h"

#include <clib/string-util.h>

#include <errno.h>
#include <limits.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if defined(_WIN32)
#include <io.h>
#include <windows.h>
#else
#include <langinfo.h>
#include <pwd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

#if defined(_WIN32)
static CInternalMutex c_system_info_name_mutex = {SRWLOCK_INIT};
#else
static CInternalMutex c_system_info_name_mutex = {PTHREAD_MUTEX_INITIALIZER};
#endif
static char* c_system_info_program_name;
static char* c_system_info_application_name;

static int c_system_get_environment (const char* name, char** value)
{
    char* result;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    result = c_environment_get (name);
    if (result == NULL)
        return -1;
    *value = result;
    return 0;
}

static int c_system_set_name (char** target, const char* name)
{
    char* copy;
    char* old;

    if (name != NULL && name[0] == '\0') {
        errno = EINVAL;
        return -1;
    }
    copy = name == NULL ? NULL : c_strdup (name);
    if (name != NULL && copy == NULL)
        return -1;
    c_internal_mutex_lock (&c_system_info_name_mutex);
    old = *target;
    *target = copy;
    c_internal_mutex_unlock (&c_system_info_name_mutex);
    c_free (old);
    return 0;
}

static bool c_system_set_name_once (char** target, const char* name)
{
    char* copy;
    bool  initialized;

    if (name != NULL && name[0] == '\0') {
        errno = EINVAL;
        return false;
    }
    copy = name == NULL ? NULL : c_strdup (name);
    if (name != NULL && copy == NULL)
        return false;
    c_internal_mutex_lock (&c_system_info_name_mutex);
    initialized = *target == NULL;
    if (initialized && copy != NULL) {
        *target = copy;
        copy = NULL;
    }
    c_internal_mutex_unlock (&c_system_info_name_mutex);
    c_free (copy);
    return initialized;
}

static int c_system_get_name (char** target, char** fallback, char** value)
{
    const char* source;
    char*       copy;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_internal_mutex_lock (&c_system_info_name_mutex);
    if (*target != NULL)
        source = *target;
    else if (fallback != NULL && *fallback != NULL)
        source = *fallback;
    else
        source = NULL;
    copy = source == NULL ? NULL : c_strdup (source);
    c_internal_mutex_unlock (&c_system_info_name_mutex);
    if (source == NULL) {
        errno = ENOENT;
        return -1;
    }
    if (copy == NULL) {
        errno = ENOMEM;
        return -1;
    }
    *value = copy;
    return 0;
}

int c_system_get_program_name (char** value)
{
    return c_system_get_name (&c_system_info_program_name, NULL, value);
}

int c_system_set_program_name (const char* name)
{
    return c_system_set_name (&c_system_info_program_name, name);
}

bool c_system_set_program_name_once (const char* name)
{
    return c_system_set_name_once (&c_system_info_program_name, name);
}

int c_system_get_application_name (char** value)
{
    return c_system_get_name (&c_system_info_application_name, &c_system_info_program_name, value);
}

int c_system_set_application_name (const char* name)
{
    return c_system_set_name (&c_system_info_application_name, name);
}

static bool c_system_program_is_candidate (const char* path)
{
#if defined(_WIN32)
    DWORD attributes = GetFileAttributesA (path);
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
#else
    struct stat status;
    return stat (path, &status) == 0 && S_ISREG (status.st_mode) && access (path, X_OK) == 0;
#endif
}

int c_system_find_program_in_path (const char* program, char** path)
{
    char*  pathList;
    char** directories;
    size_t count;
    size_t index;

    if (program == NULL || program[0] == '\0' || path == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (strchr (program, '/') != NULL || strchr (program, '\\') != NULL) {
        char* result;

        if (!c_system_program_is_candidate (program)) {
            errno = ENOENT;
            return -1;
        }
        if (c_path_is_absolute (program)) {
            result = c_strdup (program);
        } else {
            char* currentDir;

            if (c_system_get_current_dir (&currentDir) != 0)
                return -1;
            result = c_path_join (currentDir, program);
            c_free (currentDir);
        }
        if (result == NULL)
            return -1;
        *path = result;
        return 0;
    }
    pathList = c_environment_get ("PATH");
    if (pathList == NULL) {
        if (errno != ENOENT)
            return -1;
#if defined(_WIN32)
        pathList = c_strdup ("C:\\Windows\\System32;C:\\Windows");
#else
        pathList = c_strdup ("/usr/local/bin:/usr/bin:/bin");
#endif
        if (pathList == NULL)
            return -1;
    }
#if defined(_WIN32)
    directories = c_str_split (pathList, ";", 0, &count);
#else
    directories = c_str_split (pathList, ":", 0, &count);
#endif
    c_free (pathList);
    if (directories == NULL)
        return -1;
    for (index = 0; index < count; ++index) {
        char* candidate;

        candidate = c_path_join (directories[index][0] == '\0' ? "." : directories[index], program);
        if (candidate != NULL && c_system_program_is_candidate (candidate)) {
            c_strv_free (directories, count);
            *path = candidate;
            return 0;
        }
        c_free (candidate);
    }
    c_strv_free (directories, count);
    errno = ENOENT;
    return -1;
}

int c_system_get_user_name (char** value)
{
#if defined(_WIN32)
    return c_system_get_environment ("USERNAME", value);
#else
    return c_system_get_environment ("USER", value);
#endif
}

int c_system_get_real_name (char** value)
{
#if defined(_WIN32)
    return c_system_get_environment ("USERNAME", value);
#else
    struct passwd  entry;
    struct passwd* result;
    char*          buffer;
    char*          realName;
    long           required;
    size_t         bufferSize;
    int            error;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    required = sysconf (_SC_GETPW_R_SIZE_MAX);
    bufferSize = required > 0 ? (size_t)required : 16384;
    buffer = c_malloc (bufferSize);
    if (buffer == NULL)
        return -1;
    error = getpwuid_r (getuid (), &entry, buffer, bufferSize, &result);
    if (error != 0 || result == NULL) {
        c_free (buffer);
        errno = error != 0 ? error : ENOENT;
        return -1;
    }
    realName = result->pw_gecos;
    if (realName == NULL || realName[0] == '\0')
        realName = result->pw_name;
    else {
        char* separator = strchr (realName, ',');
        if (separator != NULL)
            *separator = '\0';
    }
    *value = c_strdup (realName);
    c_free (buffer);
    return *value == NULL ? -1 : 0;
#endif
}

int c_system_get_home_dir (char** value)
{
#if defined(_WIN32)
    return c_system_get_environment ("USERPROFILE", value);
#else
    return c_system_get_environment ("HOME", value);
#endif
}

int c_system_get_temp_dir (char** value)
{
#if defined(_WIN32)
    char*  result;
    DWORD  required;
    size_t capacity = 256;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (;;) {
        result = c_malloc (capacity);
        if (result == NULL)
            return -1;
        required = GetTempPathA ((DWORD)capacity, result);
        if (required == 0) {
            c_free (result);
            errno = EIO;
            return -1;
        }
        if (required < capacity) {
            *value = result;
            return 0;
        }
        c_free (result);
        if (capacity > (size_t)UINT32_MAX / 2) {
            errno = EOVERFLOW;
            return -1;
        }
        capacity *= 2;
    }
#else
    if (c_system_get_environment ("TMPDIR", value) == 0)
        return 0;
    if (errno != ENOENT)
        return -1;
    *value = c_strdup ("/tmp");
    return *value == NULL ? -1 : 0;
#endif
}

int c_system_get_current_dir (char** value)
{
#if defined(_WIN32)
    char*  result;
    DWORD  required;
    size_t capacity = 256;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (;;) {
        result = c_malloc (capacity);
        if (result == NULL)
            return -1;
        required = GetCurrentDirectoryA ((DWORD)capacity, result);
        if (required == 0) {
            c_free (result);
            errno = EIO;
            return -1;
        }
        if (required < capacity) {
            *value = result;
            return 0;
        }
        c_free (result);
        if (capacity > (size_t)UINT32_MAX / 2) {
            errno = EOVERFLOW;
            return -1;
        }
        capacity *= 2;
    }
#else
    char*  result;
    size_t capacity = 256;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (;;) {
        result = c_malloc (capacity);
        if (result == NULL)
            return -1;
        if (getcwd (result, capacity) != NULL) {
            *value = result;
            return 0;
        }
        c_free (result);
        if (errno != ERANGE) {
            return -1;
        }
        if (capacity > SIZE_MAX / 2) {
            errno = EOVERFLOW;
            return -1;
        }
        capacity *= 2;
    }
#endif
}

int c_system_get_codeset (char** value)
{
#if defined(_WIN32)
    UINT  codePage;
    char* result;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    codePage = GetACP ();
    if (codePage == 0) {
        errno = EIO;
        return -1;
    }
    result = c_malloc (32);
    if (result == NULL)
        return -1;
    (void)snprintf (result, 32, "CP%u", (unsigned int)codePage);
    *value = result;
    return 0;
#elif defined(__ANDROID__)
    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    *value = c_strdup ("UTF-8");
    return *value == NULL ? -1 : 0;
#else
    const char* codeset;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    codeset = nl_langinfo (CODESET);
    if (codeset == NULL || codeset[0] == '\0') {
        errno = ENOENT;
        return -1;
    }
    *value = c_strdup (codeset);
    return *value == NULL ? -1 : 0;
#endif
}

int c_system_get_locale (char** value)
{
    const char* localeName;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    *value = NULL;
    localeName = setlocale (LC_ALL, NULL);
    if (localeName == NULL || localeName[0] == '\0') {
        errno = ENOENT;
        return -1;
    }
    *value = c_strdup (localeName);
    return *value == NULL ? -1 : 0;
}

int c_system_get_charset (char** value, bool* isUtf8)
{
    char* codeset;

    if (value == NULL || isUtf8 == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_system_get_codeset (&codeset) != 0)
        return -1;
    *isUtf8 = strcmp (codeset, "UTF-8") == 0 || strcmp (codeset, "UTF8") == 0 || strcmp (codeset, "CP65001") == 0;
    *value = codeset;
    return 0;
}

int c_system_get_console_charset (char** value)
{
#if defined(_WIN32)
    UINT  codePage;
    char* result;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    codePage = GetConsoleOutputCP ();
    if (codePage == 0)
        codePage = GetACP ();
    if (codePage == 0) {
        errno = EIO;
        return -1;
    }
    result = c_malloc (32);
    if (result == NULL)
        return -1;
    (void)snprintf (result, 32, "CP%u", (unsigned int)codePage);
    *value = result;
    return 0;
#else
    return c_system_get_codeset (value);
#endif
}

static bool c_system_language_list_contains (char** values, size_t count, const char* value)
{
    size_t index;

    for (index = 0; index < count; ++index)
        if (strcmp (values[index], value) == 0)
            return true;
    return false;
}

static int c_system_language_list_append (char*** values, size_t* count, const char* value)
{
    char** resized;
    char*  copy;

    if (value == NULL || value[0] == '\0' || c_system_language_list_contains (*values, *count, value))
        return 0;
    copy = c_strdup (value);
    if (copy == NULL)
        return -1;
    resized = c_realloc_array (*values, *count + 2, sizeof (**values));
    if (resized == NULL) {
        c_free (copy);
        return -1;
    }
    resized[*count] = copy;
    ++*count;
    resized[*count] = NULL;
    *values = resized;
    return 0;
}

static int c_system_language_list_append_variants (char*** values, size_t* count, const char* locale)
{
    char** variants;
    size_t variantCount;
    size_t index;

    if (c_system_get_locale_variants (locale, &variants, &variantCount) != 0)
        return c_system_language_list_append (values, count, locale);
    for (index = 0; index < variantCount; ++index)
        if (c_system_language_list_append (values, count, variants[index]) != 0) {
            c_strv_free (variants, variantCount);
            return -1;
        }
    c_strv_free (variants, variantCount);
    return 0;
}

int c_system_get_language_names_with_category (const char* category, char*** values, size_t* count)
{
    const char* variables[4];
    char*       text = NULL;
    char**      pieces = NULL;
    size_t      pieceCount = 0;
    char**      result = NULL;
    size_t      resultCount = 0;
    size_t      index;

    if (category == NULL || category[0] == '\0' || values == NULL) {
        errno = EINVAL;
        return -1;
    }
    variables[0] = "LANGUAGE";
    variables[1] = "LC_ALL";
    variables[2] = category;
    variables[3] = "LANG";
    for (index = 0; index < sizeof (variables) / sizeof (variables[0]); ++index) {
        text = c_environment_get (variables[index]);
        if (text != NULL && text[0] != '\0')
            break;
        c_free (text);
        text = NULL;
        if (errno != ENOENT && errno != 0) {
            return -1;
        }
    }
    if (text != NULL) {
        pieces = c_str_split (text, ":", 0, &pieceCount);
        c_free (text);
        if (pieces == NULL)
            return -1;
        for (index = 0; index < pieceCount; ++index) {
            if (c_system_language_list_append_variants (&result, &resultCount, pieces[index]) != 0) {
                c_strv_free (pieces, pieceCount);
                c_strv_free (result, resultCount);
                return -1;
            }
        }
        c_strv_free (pieces, pieceCount);
    }
    if (c_system_language_list_append (&result, &resultCount, "C") != 0) {
        c_strv_free (result, resultCount);
        return -1;
    }
    *values = result;
    if (count != NULL)
        *count = resultCount;
    return 0;
}

int c_system_get_language_names (char*** values, size_t* count)
{
    return c_system_get_language_names_with_category ("LC_MESSAGES", values, count);
}

static char* c_system_locale_variant (const char* language, const char* territory, const char* codeset,
                                      const char* modifier, unsigned int mask)
{
    size_t languageSize = strlen (language);
    size_t territorySize = (mask & 2u) != 0 ? strlen (territory) : 0;
    size_t codesetSize = (mask & 1u) != 0 ? strlen (codeset) : 0;
    size_t modifierSize = (mask & 4u) != 0 ? strlen (modifier) : 0;
    size_t size = languageSize;
    char*  result;
    char*  output;

    if (SIZE_MAX - size < territorySize || SIZE_MAX - size - territorySize < codesetSize ||
        SIZE_MAX - size - territorySize - codesetSize < modifierSize) {
        errno = EOVERFLOW;
        return NULL;
    }
    size += territorySize + codesetSize + modifierSize;
    result = c_malloc (size + 1);
    if (result == NULL)
        return NULL;
    output = result;
    memcpy (output, language, languageSize);
    output += languageSize;
    if (territorySize != 0) {
        memcpy (output, territory, territorySize);
        output += territorySize;
    }
    if (codesetSize != 0) {
        memcpy (output, codeset, codesetSize);
        output += codesetSize;
    }
    if (modifierSize != 0) {
        memcpy (output, modifier, modifierSize);
        output += modifierSize;
    }
    *output = '\0';
    return result;
}

int c_system_get_locale_variants (const char* locale, char*** values, size_t* count)
{
    const char*  territoryStart;
    const char*  codesetStart;
    const char*  modifierStart;
    const char*  languageEnd;
    char*        language;
    char*        territory = NULL;
    char*        codeset = NULL;
    char*        modifier = NULL;
    char**       result;
    size_t       resultCount = 0;
    size_t       index;
    unsigned int mask = 0;

    if (locale == NULL || locale[0] == '\0' || values == NULL) {
        errno = EINVAL;
        return -1;
    }
    languageEnd = locale + strcspn (locale, "_.@");
    language = c_strndup (locale, (size_t)(languageEnd - locale));
    if (language == NULL)
        return -1;
    territoryStart = strchr (languageEnd, '_');
    codesetStart = strchr (languageEnd, '.');
    modifierStart = strchr (languageEnd, '@');
    if (territoryStart != NULL && (codesetStart == NULL || territoryStart < codesetStart) &&
        (modifierStart == NULL || territoryStart < modifierStart)) {
        const char* end = codesetStart != NULL ? codesetStart : modifierStart;
        if (end == NULL)
            end = locale + strlen (locale);
        territory = c_strndup (territoryStart, (size_t)(end - territoryStart));
        mask |= 2u;
    }
    if (codesetStart != NULL && (modifierStart == NULL || codesetStart < modifierStart)) {
        const char* end = modifierStart != NULL ? modifierStart : locale + strlen (locale);
        codeset = c_strndup (codesetStart, (size_t)(end - codesetStart));
        mask |= 1u;
    }
    if (modifierStart != NULL) {
        modifier = c_strdup (modifierStart);
        mask |= 4u;
    }
    result = c_malloc (((size_t)(1u << 3) + 1) * sizeof (*result));
    if (result == NULL)
        goto fail;
    for (index = 0; index <= mask; ++index) {
        unsigned int selected = mask - (unsigned int)index;

        if ((selected & ~mask) != 0)
            continue;
        result[resultCount] = c_system_locale_variant (language, territory, codeset, modifier, selected);
        if (result[resultCount] == NULL)
            goto fail_result;
        ++resultCount;
    }
    c_free (language);
    c_free (territory);
    c_free (codeset);
    c_free (modifier);
    result[resultCount] = NULL;
    *values = result;
    if (count != NULL)
        *count = resultCount;
    return 0;

fail_result:
    c_strv_free (result, resultCount);
fail:
    c_free (language);
    c_free (territory);
    c_free (codeset);
    c_free (modifier);
    return -1;
}

int c_system_get_host_name (char** value)
{
#if defined(_WIN32)
    char  buffer[256];
    DWORD size = (DWORD)sizeof (buffer);

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!GetComputerNameA (buffer, &size)) {
        errno = EIO;
        return -1;
    }
    *value = c_malloc (size + 1);
    if (*value == NULL)
        return -1;
    memcpy (*value, buffer, size);
    (*value)[size] = '\0';
    return 0;
#else
    char buffer[256];

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (gethostname (buffer, sizeof (buffer)) != 0) {
        errno = EIO;
        return -1;
    }
    buffer[sizeof (buffer) - 1] = '\0';
    *value = c_strdup (buffer);
    return *value == NULL ? -1 : 0;
#endif
}

int c_system_get_num_processors (int* value)
{
    int count = 1;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    {
        SYSTEM_INFO info;

        GetSystemInfo (&info);
        if (info.dwNumberOfProcessors > 0)
            count = info.dwNumberOfProcessors > (DWORD)INT_MAX ? INT_MAX : (int)info.dwNumberOfProcessors;
    }
#elif defined(_SC_NPROCESSORS_ONLN)
    {
        long result = sysconf (_SC_NPROCESSORS_ONLN);

        if (result > 0)
            count = result > INT_MAX ? INT_MAX : (int)result;
    }
#endif
    *value = count;
    return 0;
}

#if !defined(_WIN32)
static int c_system_get_user_directory (const char* variable, const char* fallback, char** value)
{
    char* home;
    char* configured;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    configured = c_environment_get (variable);
    if (configured != NULL) {
        if (configured[0] != '\0') {
            *value = configured;
            return 0;
        }
        c_free (configured);
    } else if (errno != ENOENT) {
        return -1;
    }
    if (c_system_get_home_dir (&home) != 0)
        return -1;
    configured = c_path_join (home, fallback);
    c_free (home);
    if (configured == NULL)
        return -1;
    *value = configured;
    return 0;
}
#endif

int c_system_get_user_data_dir (char** value)
{
#if defined(_WIN32)
    return c_system_get_environment ("APPDATA", value);
#else
    return c_system_get_user_directory ("XDG_DATA_HOME", ".local/share", value);
#endif
}

int c_system_get_user_config_dir (char** value)
{
#if defined(_WIN32)
    return c_system_get_environment ("APPDATA", value);
#else
    return c_system_get_user_directory ("XDG_CONFIG_HOME", ".config", value);
#endif
}

int c_system_get_user_cache_dir (char** value)
{
#if defined(_WIN32)
    return c_system_get_environment ("LOCALAPPDATA", value);
#else
    return c_system_get_user_directory ("XDG_CACHE_HOME", ".cache", value);
#endif
}

int c_system_get_user_runtime_dir (char** value)
{
#if defined(_WIN32)
    return c_system_get_temp_dir (value);
#else
    return c_system_get_environment ("XDG_RUNTIME_DIR", value);
#endif
}

int c_system_get_user_state_dir (char** value)
{
#if defined(_WIN32)
    return c_system_get_environment ("LOCALAPPDATA", value);
#else
    return c_system_get_user_directory ("XDG_STATE_HOME", ".local/state", value);
#endif
}

static int c_system_get_directory_list (const char* variable, const char* fallback, const char* separator,
                                        char*** values, size_t* count)
{
    char*  text;
    char** result;
    size_t resultCount = 0;

    if (values == NULL) {
        errno = EINVAL;
        return -1;
    }
    text = c_environment_get (variable);
    if (text == NULL) {
        if (errno != ENOENT)
            return -1;
        text = c_strdup (fallback);
        if (text == NULL)
            return -1;
    }
    if (text[0] == '\0') {
        c_free (text);
        text = c_strdup (fallback);
        if (text == NULL)
            return -1;
    }
    result = c_str_split (text, separator, 0, &resultCount);
    c_free (text);
    if (result == NULL)
        return -1;
    *values = result;
    if (count != NULL)
        *count = resultCount;
    return 0;
}

int c_system_get_system_data_dirs (char*** values, size_t* count)
{
#if defined(_WIN32)
    return c_system_get_directory_list ("PROGRAMDATA", "C:\\ProgramData", ";", values, count);
#else
    return c_system_get_directory_list ("XDG_DATA_DIRS", "/usr/local/share:/usr/share", ":", values, count);
#endif
}

int c_system_get_system_config_dirs (char*** values, size_t* count)
{
#if defined(_WIN32)
    return c_system_get_directory_list ("PROGRAMDATA", "C:\\ProgramData", ";", values, count);
#else
    return c_system_get_directory_list ("XDG_CONFIG_DIRS", "/etc/xdg", ":", values, count);
#endif
}

int c_system_get_os_info (const char* key, char** value)
{
#if defined(_WIN32)
    (void)key;
    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    errno = ENOTSUP;
    return -1;
#else
    const char* paths[] = {"/etc/os-release", "/usr/lib/os-release"};
    char*       data = NULL;
    size_t      size = 0;
    size_t      pathIndex;
    size_t      lineStart;
    size_t      lineEnd;

    if (key == NULL || key[0] == '\0' || strchr (key, '=') != NULL || strchr (key, '\n') != NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (pathIndex = 0; pathIndex < sizeof (paths) / sizeof (paths[0]); ++pathIndex) {
        if (c_file_read_all (paths[pathIndex], (void**)&data, &size) == 0)
            break;
        if (errno != ENOENT)
            return -1;
    }
    if (pathIndex == sizeof (paths) / sizeof (paths[0])) {
        errno = ENOENT;
        return -1;
    }
    lineStart = 0;
    while (lineStart < size) {
        size_t equals;
        size_t valueStart;
        size_t valueEnd;

        lineEnd = lineStart;
        while (lineEnd < size && data[lineEnd] != '\n')
            ++lineEnd;
        equals = lineStart;
        while (equals < lineEnd && data[equals] != '=')
            ++equals;
        if (equals != lineEnd && equals - lineStart == strlen (key) &&
            memcmp (data + lineStart, key, equals - lineStart) == 0) {
            valueStart = equals + 1;
            valueEnd = lineEnd;
            if (valueEnd > valueStart && data[valueEnd - 1] == '\r')
                --valueEnd;
            if (valueEnd - valueStart >= 2 && ((data[valueStart] == '"' && data[valueEnd - 1] == '"') ||
                                               (data[valueStart] == '\'' && data[valueEnd - 1] == '\''))) {
                ++valueStart;
                --valueEnd;
            }
            *value = c_strndup (data + valueStart, valueEnd - valueStart);
            c_free (data);
            return *value == NULL ? -1 : 0;
        }
        lineStart = lineEnd == size ? size : lineEnd + 1;
    }
    c_free (data);
    errno = ENOENT;
    return -1;
#endif
}

int c_system_get_user_special_dir (const char* name, char** value)
{
#if defined(_WIN32)
    (void)name;
    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    errno = ENOTSUP;
    return -1;
#else
    char*              home;
    static const char* names[] = {"DESKTOP",  "DOCUMENTS",   "DOWNLOAD",  "MUSIC",
                                  "PICTURES", "PUBLICSHARE", "TEMPLATES", "VIDEOS"};
    char               variable[64];
    char*              configHome;
    char*              configPath;
    char*              data = NULL;
    size_t             dataSize = 0;
    size_t             index;
    size_t             lineStart;

    if (name == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < sizeof (names) / sizeof (names[0]); ++index)
        if (strcmp (name, names[index]) == 0)
            break;
    if (index == sizeof (names) / sizeof (names[0])) {
        errno = EINVAL;
        return -1;
    }
    (void)snprintf (variable, sizeof (variable), "XDG_%s_DIR", name);
    configHome = c_environment_get ("XDG_CONFIG_HOME");
    if (configHome != NULL && configHome[0] == '\0') {
        c_free (configHome);
        configHome = NULL;
        errno = ENOENT;
    }
    if (configHome == NULL) {
        if (errno != ENOENT)
            return -1;
        if (c_system_get_home_dir (&home) != 0)
            return -1;
        configHome = c_path_join (home, ".config");
        c_free (home);
        if (configHome == NULL)
            return -1;
    }
    configPath = c_path_join (configHome, "user-dirs.dirs");
    c_free (configHome);
    if (configPath == NULL)
        return -1;
    if (c_file_read_all (configPath, (void**)&data, &dataSize) != 0) {
        int savedErrno = errno;

        c_free (configPath);
        if (savedErrno == ENOENT && strcmp (name, "DESKTOP") == 0) {
            if (c_system_get_home_dir (&home) != 0)
                return -1;
            configPath = c_path_join (home, "Desktop");
            c_free (home);
            if (configPath == NULL)
                return -1;
            *value = configPath;
            return 0;
        }
        errno = savedErrno;
        return -1;
    }
    c_free (configPath);
    lineStart = 0;
    while (lineStart < dataSize) {
        size_t lineEnd = lineStart;
        size_t equals;
        size_t valueStart;
        size_t valueEnd;

        while (lineEnd < dataSize && data[lineEnd] != '\n')
            ++lineEnd;
        equals = lineStart;
        while (equals < lineEnd && data[equals] != '=')
            ++equals;
        if (equals - lineStart == strlen (variable) && memcmp (data + lineStart, variable, equals - lineStart) == 0 &&
            equals < lineEnd) {
            valueStart = equals + 1;
            valueEnd = lineEnd;
            if (valueEnd > valueStart && data[valueEnd - 1] == '\r')
                --valueEnd;
            if (valueEnd - valueStart >= 2 && data[valueStart] == '"' && data[valueEnd - 1] == '"') {
                ++valueStart;
                --valueEnd;
            }
            if (valueEnd - valueStart >= 5 && memcmp (data + valueStart, "$HOME", 5) == 0 &&
                (valueEnd - valueStart == 5 || data[valueStart + 5] == '/')) {
                char* suffix;

                if (c_system_get_home_dir (&home) != 0) {
                    c_free (data);
                    return -1;
                }
                suffix = c_strndup (
                    data + valueStart + 5 + ((valueStart + 5 < valueEnd && data[valueStart + 5] == '/') ? 1 : 0),
                    valueEnd - valueStart - 5 - ((valueStart + 5 < valueEnd && data[valueStart + 5] == '/') ? 1 : 0));
                configPath = suffix == NULL ? NULL : c_path_join (home, suffix);
                c_free (suffix);
                c_free (home);
                c_free (data);
                if (configPath == NULL)
                    return -1;
                *value = configPath;
                return 0;
            }
            *value = c_strndup (data + valueStart, valueEnd - valueStart);
            c_free (data);
            return *value == NULL ? -1 : 0;
        }
        lineStart = lineEnd == dataSize ? dataSize : lineEnd + 1;
    }
    c_free (data);
    if (strcmp (name, "DESKTOP") == 0) {
        if (c_system_get_home_dir (&home) != 0)
            return -1;
        configPath = c_path_join (home, "Desktop");
        c_free (home);
        if (configPath == NULL)
            return -1;
        *value = configPath;
        return 0;
    }
    errno = ENOENT;
    return -1;
#endif
}
