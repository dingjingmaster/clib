#include "option.h"

#include "ascii.h"
#include "memory.h"
#include "path.h"
#include "quark.h"
#include "string-util.h"
#include "system-info.h"

#include "string-view.h"
#include <clib/string.h>

#include <errno.h>
#include <limits.h>
#include <string.h>

struct _COptionGroup
{
    char*                title;
    COptionEntry*        entries;
    size_t               count;
    COptionGroupCallback preParse;
    COptionGroupCallback postParse;
    void*                callbackData;
};

struct _COptionContext
{
    char*                  summary;
    char*                  description;
    COptionEntry*          entries;
    size_t                 count;
    bool                   helpEnabled;
    bool                   ignoreUnknown;
    bool                   strictPosix;
    bool                   parsed;
    COptionContextCallback callback;
    void*                  callbackData;
    COptionTranslateFunc   translate;
    void*                  translateData;
    struct
    {
        char*                title;
        size_t               first;
        COptionGroupCallback preParse;
        COptionGroupCallback postParse;
        void*                callbackData;
    }*                   groups;
    size_t               groupCount;
    COptionGroupCallback mainPreParse;
    COptionGroupCallback mainPostParse;
    void*                mainCallbackData;
    COptionGroup         mainCallbackGroup;
};

static const COptionEntry* c_option_long (const COptionEntry* entries, size_t count, const char* name, size_t size)
{
    size_t index;
    for (index = 0; index < count; ++index)
        if (entries[index].longName != NULL && strlen (entries[index].longName) == size &&
            memcmp (entries[index].longName, name, size) == 0)
            return &entries[index];
    return NULL;
}

static const COptionEntry* c_option_short (const COptionEntry* entries, size_t count, char name)
{
    size_t index;
    for (index = 0; index < count; ++index)
        if (entries[index].shortName == name)
            return &entries[index];
    return NULL;
}

static const COptionEntry* c_option_remaining (const COptionEntry* entries, size_t count)
{
    size_t index;

    for (index = 0; index < count; ++index)
        if (entries[index].longName != NULL && entries[index].longName[0] == '\0')
            return &entries[index];
    return NULL;
}

static bool c_option_entry_has_optional_arg (const COptionEntry* entry)
{
    return entry->arg != C_OPTION_ARG_NONE && (entry->flags & C_OPTION_FLAG_OPTIONAL_ARG) != 0;
}

static bool c_option_entry_has_no_arg (const COptionEntry* entry)
{
    return entry->arg == C_OPTION_ARG_CALLBACK && (entry->flags & C_OPTION_FLAG_NO_ARG) != 0;
}

static int c_option_callback_name (const COptionEntry* entry, char shortName, char** name)
{
    size_t length;

    if (shortName != '\0') {
        *name = c_strdup ("- ");
        if (*name == NULL)
            return -1;
        (*name)[1] = shortName;
        return 0;
    }
    if (entry->longName == NULL) {
        errno = EINVAL;
        return -1;
    }
    length = strlen (entry->longName);
    if (length > SIZE_MAX - 3) {
        errno = EOVERFLOW;
        return -1;
    }
    *name = c_malloc (length + 3);
    if (*name == NULL)
        return -1;
    (*name)[0] = '-';
    (*name)[1] = '-';
    memcpy (*name + 2, entry->longName, length + 1);
    return 0;
}

static int c_option_append_string_array (void* target, const char* value)
{
    char** values;
    char*  stringValue;
    size_t count = 0;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    stringValue = c_strdup (value);
    if (stringValue == NULL)
        return -1;
    if (target == NULL) {
        c_free (stringValue);
        return 0;
    }
    values = *(char***)target;
    if (values != NULL)
        while (values[count] != NULL)
            ++count;
    values = c_realloc_array (values, count + 2, sizeof (*values));
    if (values == NULL) {
        c_free (stringValue);
        return -1;
    }
    values[count] = stringValue;
    values[count + 1] = NULL;
    *(char***)target = values;
    return 0;
}

static int c_option_value (const COptionEntry* entry, const char* optionName, const char* value, void* userData)
{
    int64_t  integerValue;
    uint64_t unsignedValue;
    bool     booleanValue;
    double   doubleValue;
    size_t   consumed;
    char*    stringValue;
    if (entry->arg == C_OPTION_ARG_NONE) {
        if (entry->target != NULL)
            *(bool*)entry->target = (entry->flags & C_OPTION_FLAG_REVERSE) == 0;
        return 0;
    }
    if (entry->arg == C_OPTION_ARG_CALLBACK) {
        COptionArgFunc callback;

        if (entry->target == NULL || optionName == NULL) {
            errno = EINVAL;
            return -1;
        }
        callback = *(COptionArgFunc*)entry->target;
        if (callback == NULL || !callback (optionName, value, userData)) {
            errno = EINVAL;
            return -1;
        }
        return 0;
    }
    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (entry->arg == C_OPTION_ARG_STRING || entry->arg == C_OPTION_ARG_FILENAME) {
        stringValue = c_malloc (strlen (value) + 1);
        if (stringValue == NULL)
            return -1;
        memcpy (stringValue, value, strlen (value) + 1);
        if (entry->target != NULL) {
            c_free (*(char**)entry->target);
            *(char**)entry->target = stringValue;
        } else
            c_free (stringValue);
        return 0;
    }
    if (entry->arg == C_OPTION_ARG_STRING_ARRAY || entry->arg == C_OPTION_ARG_FILENAME_ARRAY) {
        return c_option_append_string_array (entry->target, value);
    }
    if (entry->arg == C_OPTION_ARG_BOOLEAN) {
        if (strcmp (value, "true") == 0 || strcmp (value, "1") == 0)
            booleanValue = true;
        else if (strcmp (value, "false") == 0 || strcmp (value, "0") == 0)
            booleanValue = false;
        else {
            errno = EINVAL;
            return -1;
        }
        if (entry->target != NULL)
            *(bool*)entry->target = booleanValue;
        return 0;
    }
    if (entry->arg == C_OPTION_ARG_DOUBLE) {
        if (c_ascii_to_double (c_string_view_from_cstr (value), &doubleValue, &consumed) != 0 ||
            value[consumed] != '\0') {
            errno = EINVAL;
            return -1;
        }
        if (entry->target != NULL)
            *(double*)entry->target = doubleValue;
        return 0;
    }
    if (entry->arg == C_OPTION_ARG_UINT64 || entry->arg == C_OPTION_ARG_UINT32) {
        if (c_ascii_to_uint64 (c_string_view_from_cstr (value), 0, &unsignedValue, &consumed) != 0 ||
            value[consumed] != '\0') {
            errno = EINVAL;
            return -1;
        }
        if (entry->arg == C_OPTION_ARG_UINT32 && unsignedValue > UINT32_MAX) {
            errno = ERANGE;
            return -1;
        }
        if (entry->target != NULL && entry->arg == C_OPTION_ARG_UINT64)
            *(uint64_t*)entry->target = unsignedValue;
        else if (entry->target != NULL)
            *(uint32_t*)entry->target = (uint32_t)unsignedValue;
        return 0;
    }
    if (c_ascii_to_int64 (c_string_view_from_cstr (value), 0, &integerValue, &consumed) != 0 ||
        value[consumed] != '\0') {
        errno = EINVAL;
        return -1;
    }
    if (entry->arg == C_OPTION_ARG_INT32) {
        if (integerValue < INT32_MIN || integerValue > INT32_MAX) {
            errno = ERANGE;
            return -1;
        }
        if (entry->target != NULL)
            *(int32_t*)entry->target = (int32_t)integerValue;
        return 0;
    }
    if (entry->target != NULL)
        *(int64_t*)entry->target = integerValue;
    return 0;
}

static int c_option_parse_full (int* argc, char*** argv, const COptionEntry* entries, size_t count, bool ignoreUnknown,
                                bool strictPosix, void* userData)
{
    int                 readIndex;
    int                 writeIndex = 1;
    int                 argumentCount;
    char**              arguments;
    const COptionEntry* entry;
    const char*         value;
    const COptionEntry* remaining;
    size_t              nameSize;
    size_t              index;
    bool                endOptions = false;
    if (argc == NULL || argv == NULL || *argv == NULL || *argc < 1 || (count != 0 && entries == NULL)) {
        errno = EINVAL;
        return -1;
    }
    argumentCount = *argc;
    arguments = *argv;
    remaining = c_option_remaining (entries, count);
    for (readIndex = 1; readIndex < argumentCount; ++readIndex) {
        const char* argument = arguments[readIndex];
        if (!endOptions && strcmp (argument, "--") == 0) {
            endOptions = true;
            continue;
        }
        if (!endOptions && argument[0] == '-' && argument[1] == '-' && argument[2] != '\0') {
            value = NULL;
            nameSize = strlen (argument + 2);
            for (index = 0; index < nameSize; ++index)
                if (argument[2 + index] == '=') {
                    value = argument + 3 + index;
                    nameSize = index;
                    break;
                }
            entry = c_option_long (entries, count, argument + 2, nameSize);
            if (entry == NULL) {
                if (!ignoreUnknown) {
                    errno = EINVAL;
                    return -1;
                }
                arguments[writeIndex++] = arguments[readIndex];
                continue;
            }
            if (entry->arg == C_OPTION_ARG_NONE && value != NULL) {
                errno = EINVAL;
                return -1;
            }
            if (value != NULL && c_option_entry_has_no_arg (entry)) {
                errno = EINVAL;
                return -1;
            }
            if (value == NULL && entry->arg != C_OPTION_ARG_NONE && !c_option_entry_has_optional_arg (entry) &&
                !c_option_entry_has_no_arg (entry)) {
                if (++readIndex >= argumentCount) {
                    errno = EINVAL;
                    return -1;
                }
                value = arguments[readIndex];
            }
            if (value != NULL || !c_option_entry_has_optional_arg (entry) || entry->arg == C_OPTION_ARG_CALLBACK) {
                char* optionName = NULL;
                int   result;

                if (entry->arg == C_OPTION_ARG_CALLBACK && c_option_callback_name (entry, '\0', &optionName) != 0)
                    return -1;
                result = c_option_value (entry, optionName, value, userData);
                c_free (optionName);
                if (result != 0)
                    return -1;
            }
            continue;
        }
        if (!endOptions && argument[0] == '-' && argument[1] != '\0' && argument[1] != '-') {
            for (index = 1; argument[index] != '\0'; ++index) {
                entry = c_option_short (entries, count, argument[index]);
                if (entry == NULL) {
                    if (!ignoreUnknown) {
                        errno = EINVAL;
                        return -1;
                    }
                    break;
                }
                value = NULL;
                if (entry->arg != C_OPTION_ARG_NONE) {
                    if (argument[index + 1] != '\0' && !c_option_entry_has_no_arg (entry))
                        value = argument + index + 1;
                    else if (!c_option_entry_has_optional_arg (entry) && !c_option_entry_has_no_arg (entry))
                        value = ++readIndex < argumentCount ? arguments[readIndex] : NULL;
                    if (value == NULL && !c_option_entry_has_optional_arg (entry) &&
                        !c_option_entry_has_no_arg (entry)) {
                        errno = EINVAL;
                        return -1;
                    }
                    if (value != NULL || entry->arg == C_OPTION_ARG_CALLBACK) {
                        char* optionName = NULL;
                        int   result;

                        if (entry->arg == C_OPTION_ARG_CALLBACK &&
                            c_option_callback_name (entry, argument[index], &optionName) != 0)
                            return -1;
                        result = c_option_value (entry, optionName, value, userData);
                        c_free (optionName);
                        if (result != 0)
                            return -1;
                    }
                    break;
                }
                if (c_option_value (entry, NULL, NULL, userData) != 0)
                    return -1;
            }
            continue;
        }
        if (!endOptions && strictPosix) {
            while (readIndex < argumentCount)
                arguments[writeIndex++] = arguments[readIndex++];
            break;
        }
        if (remaining != NULL) {
            if ((remaining->arg != C_OPTION_ARG_STRING_ARRAY && remaining->arg != C_OPTION_ARG_FILENAME_ARRAY) ||
                c_option_value (remaining, NULL, argument, userData) != 0)
                return -1;
            continue;
        }
        arguments[writeIndex++] = arguments[readIndex];
    }
    arguments[writeIndex] = NULL;
    *argc = writeIndex;
    return 0;
}

int c_option_parse (int* argc, char*** argv, const COptionEntry* entries, size_t count, bool ignoreUnknown)
{
    return c_option_parse_with_data (argc, argv, entries, count, ignoreUnknown, NULL);
}

int c_option_parse_with_data (int* argc, char*** argv, const COptionEntry* entries, size_t count, bool ignoreUnknown,
                              void* userData)
{
    return c_option_parse_full (argc, argv, entries, count, ignoreUnknown, false, userData);
}

CQuark c_option_error_quark (void)
{
    return c_quark_from_static_string ("clib-option-error-quark");
}

COptionContext* c_option_context_new (const char* summary)
{
    COptionContext* context = c_malloc0 (sizeof (*context));
    if (context == NULL)
        return NULL;
    context->helpEnabled = true;
    if (summary != NULL) {
        context->summary = c_strdup (summary);
        if (context->summary == NULL) {
            c_option_context_free (context);
            return NULL;
        }
    }
    return context;
}

int c_option_context_add_entries (COptionContext* context, const COptionEntry* entries, size_t count)
{
    COptionEntry* copy;
    if (context == NULL || (count != 0 && entries == NULL) || context->parsed) {
        errno = EINVAL;
        return -1;
    }
    if (count == 0)
        return 0;
    copy = c_realloc_array (context->entries, context->count + count, sizeof (*copy));
    if (copy == NULL)
        return -1;
    memcpy (copy + context->count, entries, count * sizeof (*copy));
    context->entries = copy;
    context->count += count;
    return 0;
}

int c_option_context_add_group (COptionContext* context, const char* title, const COptionEntry* entries, size_t count)
{
    char* groupTitle;
    void* groups;
    if (context == NULL || title == NULL || (count != 0 && entries == NULL) || context->parsed) {
        errno = EINVAL;
        return -1;
    }
    groupTitle = c_strdup (title);
    if (groupTitle == NULL)
        return -1;
    groups = c_realloc_array (context->groups, context->groupCount + 1, sizeof (*context->groups));
    if (groups == NULL) {
        c_free (groupTitle);
        return -1;
    }
    context->groups = groups;
    context->groups[context->groupCount].title = groupTitle;
    context->groups[context->groupCount].first = context->count;
    context->groups[context->groupCount].preParse = NULL;
    context->groups[context->groupCount].postParse = NULL;
    context->groups[context->groupCount].callbackData = NULL;
    if (count != 0 && c_option_context_add_entries (context, entries, count) != 0) {
        c_free (groupTitle);
        return -1;
    }
    context->groupCount++;
    return 0;
}

int c_option_context_add_option_group (COptionContext* context, COptionGroup* group)
{
    char* groupTitle;
    void* groups;

    if (context == NULL || group == NULL || context->parsed) {
        errno = EINVAL;
        return -1;
    }
    groupTitle = c_strdup (group->title == NULL ? "" : group->title);
    if (groupTitle == NULL)
        return -1;
    groups = c_realloc_array (context->groups, context->groupCount + 1, sizeof (*context->groups));
    if (groups == NULL) {
        c_free (groupTitle);
        return -1;
    }
    context->groups = groups;
    context->groups[context->groupCount].title = groupTitle;
    context->groups[context->groupCount].first = context->count;
    context->groups[context->groupCount].preParse = group->preParse;
    context->groups[context->groupCount].postParse = group->postParse;
    context->groups[context->groupCount].callbackData = group->callbackData;
    if (group->count != 0 && c_option_context_add_entries (context, group->entries, group->count) != 0) {
        c_free (groupTitle);
        return -1;
    }
    context->groupCount++;
    c_option_group_free (group);
    return 0;
}

int c_option_context_set_main_group (COptionContext* context, COptionGroup* group)
{
    if (context == NULL || group == NULL || context->parsed) {
        errno = EINVAL;
        return -1;
    }
    context->mainPreParse = group->preParse;
    context->mainPostParse = group->postParse;
    context->mainCallbackData = group->callbackData;
    context->mainCallbackGroup = *group;
    if (group->count != 0 && c_option_context_add_entries (context, group->entries, group->count) != 0) {
        context->mainCallbackGroup.title = NULL;
        context->mainCallbackGroup.entries = NULL;
        return -1;
    }
    group->title = NULL;
    group->entries = NULL;
    group->count = 0;
    c_option_group_free (group);
    return 0;
}

const COptionGroup* c_option_context_get_main_group (const COptionContext* context)
{
    if (context == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return context->mainCallbackGroup.title == NULL && context->mainCallbackGroup.entries == NULL
               ? NULL
               : &context->mainCallbackGroup;
}

const char* c_option_context_get_summary (const COptionContext* context)
{
    return context == NULL ? NULL : context->summary;
}

int c_option_context_set_summary (COptionContext* context, const char* summary)
{
    char* copy = NULL;

    if (context == NULL || context->parsed) {
        errno = EINVAL;
        return -1;
    }
    if (summary != NULL) {
        copy = c_strdup (summary);
        if (copy == NULL)
            return -1;
    }
    c_free (context->summary);
    context->summary = copy;
    return 0;
}

int c_option_context_set_description (COptionContext* context, const char* description)
{
    char* copy = NULL;

    if (context == NULL || context->parsed) {
        errno = EINVAL;
        return -1;
    }
    if (description != NULL) {
        copy = c_strdup (description);
        if (copy == NULL)
            return -1;
    }
    c_free (context->description);
    context->description = copy;
    return 0;
}

const char* c_option_context_get_description (const COptionContext* context)
{
    return context == NULL ? NULL : context->description;
}

int c_option_context_set_help_enabled (COptionContext* context, bool helpEnabled)
{
    if (context == NULL || context->parsed) {
        errno = EINVAL;
        return -1;
    }
    context->helpEnabled = helpEnabled;
    return 0;
}

bool c_option_context_get_help_enabled (const COptionContext* context)
{
    return context != NULL && context->helpEnabled;
}

int c_option_context_set_ignore_unknown_options (COptionContext* context, bool ignoreUnknown)
{
    if (context == NULL || context->parsed) {
        errno = EINVAL;
        return -1;
    }
    context->ignoreUnknown = ignoreUnknown;
    return 0;
}

bool c_option_context_get_ignore_unknown_options (const COptionContext* context)
{
    return context != NULL && context->ignoreUnknown;
}

int c_option_context_set_strict_posix (COptionContext* context, bool strictPosix)
{
    if (context == NULL || context->parsed) {
        errno = EINVAL;
        return -1;
    }
    context->strictPosix = strictPosix;
    return 0;
}

bool c_option_context_get_strict_posix (const COptionContext* context)
{
    return context != NULL && context->strictPosix;
}

int c_option_context_set_translate_func (COptionContext* context, COptionTranslateFunc translate, void* userData)
{
    if (context == NULL || context->parsed) {
        errno = EINVAL;
        return -1;
    }
    context->translate = translate;
    context->translateData = userData;
    return 0;
}

static const char* c_option_translate (const COptionContext* context, const char* text)
{
    const char* translated;

    if (text == NULL || context->translate == NULL) {
        return text;
    }
    translated = context->translate (text, context->translateData);
    return translated == NULL ? text : translated;
}

static bool c_option_entry_is_help_visible (const COptionEntry* entry)
{
    return (entry->flags & C_OPTION_FLAG_HIDDEN) == 0 && (entry->longName == NULL || entry->longName[0] != '\0');
}

static bool c_option_context_has_short_name (const COptionContext* context, char shortName)
{
    size_t index;

    for (index = 0; index != context->count; ++index) {
        if (context->entries[index].shortName == shortName)
            return true;
    }
    return false;
}

static size_t c_option_group_end (const COptionContext* context, size_t groupIndex)
{
    return groupIndex + 1 == context->groupCount ? context->count : context->groups[groupIndex + 1].first;
}

static bool c_option_entry_group_index (const COptionContext* context, size_t entryIndex, size_t* groupIndex)
{
    size_t index;

    for (index = 0; index != context->groupCount; ++index) {
        if (entryIndex >= context->groups[index].first && entryIndex < c_option_group_end (context, index)) {
            *groupIndex = index;
            return true;
        }
    }
    return false;
}

static int c_option_help_append_entry (const COptionContext* context, CString* output, const COptionEntry* entry)
{
    char        shortName[3];
    const char* argumentName;
    const char* argumentDisplay;
    bool        optionalArg;

    if (c_string_append (output, "  ") != 0)
        return -1;
    if (entry->shortName != '\0') {
        shortName[0] = '-';
        shortName[1] = entry->shortName;
        shortName[2] = '\0';
        if (c_string_append (output, shortName) != 0)
            return -1;
    } else if (entry->longName != NULL && c_string_append (output, "  ") != 0) {
        return -1;
    }
    if (entry->longName != NULL) {
        if (entry->shortName != '\0' && c_string_append (output, ", ") != 0)
            return -1;
        if (c_string_append (output, "--") != 0 || c_string_append (output, entry->longName) != 0)
            return -1;
    }
    argumentName = entry->argDescription != NULL                                               ? entry->argDescription
                   : entry->arg == C_OPTION_ARG_STRING                                         ? " STRING"
                   : entry->arg == C_OPTION_ARG_INT64                                          ? " INT64"
                   : entry->arg == C_OPTION_ARG_BOOLEAN                                        ? " BOOLEAN"
                   : entry->arg == C_OPTION_ARG_DOUBLE                                         ? " DOUBLE"
                   : entry->arg == C_OPTION_ARG_INT32                                          ? " INT32"
                   : entry->arg == C_OPTION_ARG_STRING_ARRAY                                   ? " STRINGS"
                   : entry->arg == C_OPTION_ARG_UINT64                                         ? " UINT64"
                   : entry->arg == C_OPTION_ARG_UINT32                                         ? " UINT32"
                   : entry->arg == C_OPTION_ARG_FILENAME                                       ? " FILENAME"
                   : entry->arg == C_OPTION_ARG_FILENAME_ARRAY                                 ? " FILENAMES"
                   : entry->arg == C_OPTION_ARG_CALLBACK && !c_option_entry_has_no_arg (entry) ? " ARG"
                                                                                               : "";
    optionalArg = c_option_entry_has_optional_arg (entry);
    argumentDisplay =
        optionalArg && entry->argDescription == NULL && argumentName[0] == ' ' ? argumentName + 1 : argumentName;
    if (optionalArg) {
        if (c_string_append (output, " [") != 0)
            return -1;
    } else if (entry->argDescription != NULL) {
        if (c_string_append_char (output, ' ') != 0)
            return -1;
    }
    if (c_string_append (output, c_option_translate (context, argumentDisplay)) != 0)
        return -1;
    if (optionalArg && c_string_append_char (output, ']') != 0)
        return -1;
    if ((entry->flags & C_OPTION_FLAG_DEPRECATED) != 0 &&
        (c_string_append (output, " (") != 0 ||
         c_string_append (output, c_option_translate (context, "deprecated")) != 0 ||
         c_string_append_char (output, ')') != 0))
        return -1;
    if (entry->description != NULL && (c_string_append (output, "  ") != 0 ||
                                       c_string_append (output, c_option_translate (context, entry->description)) != 0))
        return -1;
    return c_string_append_char (output, '\n');
}

static int c_option_help_append_builtin (const COptionContext* context, CString* output)
{
    char token = c_option_context_has_short_name (context, 'h') ? '?' : 'h';

    if (!context->helpEnabled)
        return 0;
    if (c_string_append (output, c_option_translate (context, "Help Options:")) != 0 ||
        c_string_append (output, "\n  -") != 0 || c_string_append_char (output, token) != 0 ||
        c_string_append (output, ", --help  ") != 0 ||
        c_string_append (output, c_option_translate (context, "Show help options")) != 0 ||
        c_string_append_char (output, '\n') != 0)
        return -1;
    if (context->groupCount != 0 &&
        (c_string_append (output, "    --help-all  ") != 0 ||
         c_string_append (output, c_option_translate (context, "Show all help options")) != 0 ||
         c_string_append_char (output, '\n') != 0))
        return -1;
    return 0;
}

int c_option_context_get_help (const COptionContext* context, char** help)
{
    CString* output;
    size_t   index;

    if (context == NULL || help == NULL) {
        errno = EINVAL;
        return -1;
    }
    output = c_string_new (context->summary == NULL ? "" : c_option_translate (context, context->summary));
    if (output == NULL)
        return -1;
    if (context->summary != NULL && c_string_append_char (output, '\n') != 0)
        goto error;
    if (c_option_help_append_builtin (context, output) != 0)
        goto error;
    for (index = 0; index != context->count; ++index) {
        const COptionEntry* entry = &context->entries[index];
        size_t              entryGroup;

        if (!c_option_entry_is_help_visible (entry))
            continue;
        if (c_option_entry_group_index (context, index, &entryGroup) && (entry->flags & C_OPTION_FLAG_IN_MAIN) == 0)
            continue;
        if (c_option_help_append_entry (context, output, entry) != 0)
            goto error;
    }
    for (index = 0; index != context->groupCount; ++index) {
        size_t entryIndex;
        size_t end = c_option_group_end (context, index);
        bool   hasVisible = false;

        for (entryIndex = context->groups[index].first; entryIndex != end; ++entryIndex) {
            const COptionEntry* entry = &context->entries[entryIndex];
            if (c_option_entry_is_help_visible (entry) && (entry->flags & C_OPTION_FLAG_IN_MAIN) == 0) {
                hasVisible = true;
                break;
            }
        }
        if (!hasVisible)
            continue;
        if (c_string_append (output, c_option_translate (context, context->groups[index].title)) != 0 ||
            c_string_append_char (output, ':') != 0 || c_string_append_char (output, '\n') != 0)
            goto error;
        for (entryIndex = context->groups[index].first; entryIndex != end; ++entryIndex) {
            const COptionEntry* entry = &context->entries[entryIndex];
            if (c_option_entry_is_help_visible (entry) && (entry->flags & C_OPTION_FLAG_IN_MAIN) == 0 &&
                c_option_help_append_entry (context, output, entry) != 0)
                goto error;
        }
    }
    if (context->description != NULL) {
        if (c_string_append (output, c_option_translate (context, context->description)) != 0 ||
            c_string_append_char (output, '\n') != 0)
            goto error;
    }
    return c_string_free_to_data (output, help, &index);

error:
    c_string_free (output);
    return -1;
}

int c_option_context_set_callback (COptionContext* context, COptionContextCallback callback, void* userData)
{
    if (context == NULL || context->parsed) {
        errno = EINVAL;
        return -1;
    }
    context->callback = callback;
    context->callbackData = userData;
    return 0;
}

int c_option_context_parse (COptionContext* context, int* argc, char*** argv, bool ignoreUnknown)
{
    size_t index;
    char*  programName = NULL;
    if (context == NULL || context->parsed) {
        errno = EINVAL;
        return -1;
    }
    if (argc != NULL && argv != NULL && *argv != NULL && *argc > 0 && (*argv)[0] != NULL)
        programName = c_path_basename ((*argv)[0]);
    c_system_set_program_name_once (programName != NULL ? programName : "<unknown>");
    c_free (programName);
    if (context->mainPreParse != NULL &&
        !context->mainPreParse (&context->mainCallbackGroup, context->mainCallbackData)) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index != context->groupCount; ++index) {
        if (context->groups[index].preParse != NULL) {
            COptionGroup group = {context->groups[index].title,
                                  context->entries + context->groups[index].first,
                                  index + 1 == context->groupCount
                                      ? context->count - context->groups[index].first
                                      : context->groups[index + 1].first - context->groups[index].first,
                                  context->groups[index].preParse,
                                  context->groups[index].postParse,
                                  context->groups[index].callbackData};
            if (!context->groups[index].preParse (&group, context->groups[index].callbackData)) {
                errno = EINVAL;
                return -1;
            }
        }
    }
    if (c_option_parse_full (argc, argv, context->entries, context->count, ignoreUnknown || context->ignoreUnknown,
                             context->strictPosix, context->callbackData) != 0)
        return -1;
    context->parsed = true;
    for (index = 0; index != context->groupCount; ++index) {
        if (context->groups[index].postParse != NULL) {
            COptionGroup group = {context->groups[index].title,
                                  context->entries + context->groups[index].first,
                                  index + 1 == context->groupCount
                                      ? context->count - context->groups[index].first
                                      : context->groups[index + 1].first - context->groups[index].first,
                                  context->groups[index].preParse,
                                  context->groups[index].postParse,
                                  context->groups[index].callbackData};
            if (!context->groups[index].postParse (&group, context->groups[index].callbackData)) {
                errno = EINVAL;
                return -1;
            }
        }
    }
    if (context->mainPostParse != NULL &&
        !context->mainPostParse (&context->mainCallbackGroup, context->mainCallbackData)) {
        errno = EINVAL;
        return -1;
    }
    if (context->callback != NULL && !context->callback (argc, argv, context->callbackData)) {
        errno = EINVAL;
        return -1;
    }
    return 0;
}

int c_option_context_parse_strv (COptionContext* context, char*** argv)
{
    int argc = 0;

    if (argv == NULL || *argv == NULL) {
        errno = EINVAL;
        return -1;
    }
    while ((*argv)[argc] != NULL)
        ++argc;
    return c_option_context_parse (context, &argc, argv, false);
}

void c_option_context_free (COptionContext* context)
{
    if (context != NULL) {
        size_t index;
        c_free (context->summary);
        c_free (context->description);
        c_free (context->entries);
        for (index = 0; index != context->groupCount; ++index)
            c_free (context->groups[index].title);
        c_free (context->groups);
        c_free (context->mainCallbackGroup.title);
        c_free (context->mainCallbackGroup.entries);
        c_free (context);
    }
}

COptionGroup* c_option_group_new (const char* title)
{
    COptionGroup* group = c_malloc0 (sizeof (*group));
    if (group == NULL)
        return NULL;
    if (title != NULL) {
        group->title = c_strdup (title);
        if (group->title == NULL) {
            c_option_group_free (group);
            return NULL;
        }
    }
    return group;
}

int c_option_group_add_entries (COptionGroup* group, const COptionEntry* entries, size_t count)
{
    COptionEntry* copy;
    if (group == NULL || (count != 0 && entries == NULL)) {
        errno = EINVAL;
        return -1;
    }
    if (count == 0)
        return 0;
    copy = c_realloc_array (group->entries, group->count + count, sizeof (*copy));
    if (copy == NULL)
        return -1;
    memcpy (copy + group->count, entries, count * sizeof (*copy));
    group->entries = copy;
    group->count += count;
    return 0;
}

int c_option_group_set_parse_hooks (COptionGroup* group, COptionGroupCallback preParse, COptionGroupCallback postParse,
                                    void* userData)
{
    if (group == NULL) {
        errno = EINVAL;
        return -1;
    }
    group->preParse = preParse;
    group->postParse = postParse;
    group->callbackData = userData;
    return 0;
}

const char* c_option_group_get_title (const COptionGroup* group)
{
    return group == NULL ? NULL : group->title;
}

void c_option_group_free (COptionGroup* group)
{
    if (group != NULL) {
        c_free (group->title);
        c_free (group->entries);
        c_free (group);
    }
}
