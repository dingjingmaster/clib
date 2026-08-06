#include <clib/glib-compat.h>

#include <string.h>

static gboolean idle_cb (gpointer data)
{
    gint* value = (gint*)data;

    ++*value;
    return FALSE;
}

static gint compare_int_ptr (gconstpointer left, gconstpointer right)
{
    const gint* leftValue = (const gint*)left;
    const gint* rightValue = (const gint*)right;

    return (*leftValue > *rightValue) - (*leftValue < *rightValue);
}

static const gchar* option_translate (const gchar* text, gpointer data)
{
    (void)data;
    if (strcmp (text, "summary") == 0)
        return "translated summary";
    if (strcmp (text, "description") == 0)
        return "translated description";
    return text;
}

int main (void)
{
    gchar* values[] = {(gchar*)"alpha", (gchar*)"beta", NULL};
    gchar buffer[8];
    gint32 signed32 = -1;
    guint32 unsigned32 = 1;
    gdouble number = 1.5;
    gchar* copy = g_strdup ("value");
    gchar* allocated = g_new0 (gchar, 4);
    gchar* joined;
    gchar* lower;
    gchar* upper;
    gchar* path;
    gchar* basename;
    gboolean ok;
    GVariant* variant;
    GVariant* boolVariant;
    GVariant* intVariant;
    GVariant* uintVariant;
    GVariant* doubleVariant;
    GVariant* normalVariant;
    GVariant* swappedVariant;
    GVariant* parsedVariant;
    GVariant* maybe;
    GVariant* maybeChild = NULL;
    GVariant* strvVariant;
    GVariant* objvVariant;
    GVariant* bytestringVariant;
    GVariant* tupleVariant;
    GVariant* tupleChildren[2];
    GVariantBuilder* variantBuilder;
    GVariant* builderTuple;
    GVariantIter* variantIter = NULL;
    CStringView builderText;
    gchar** duplicatedValues = NULL;
    gchar** splitValues = NULL;
    gchar* duplicatedBytes = NULL;
    gchar* printedVariant = NULL;
    gchar* typeString = NULL;
    gchar* fileContents = NULL;
    gchar* tmpName = NULL;
    GBytes* variantBytes = NULL;
    const void* variantData = NULL;
    guint8 storedVariant[64];
    gsize variantSize = 0;
    gsize duplicatedCount = 0;
    gsize duplicatedBytesSize = 0;
    gsize fileContentsSize = 0;
    gboolean iterBool = FALSE;
    gboolean boolValue = FALSE;
    gint32 intValue = 0;
    guint32 uintValue = 0;
    gdouble doubleValue = 0.0;
    gboolean iterHasValue = FALSE;
    gint64 builderInteger = 0;
    GLogLevelMask mask;
    GCharsetEncoding encoding;
    gboolean buffered = FALSE;
    GMainContext* context;
    GSource* source;
    GIOChannel* channel;
    GIOCondition condition = G_IO_IN;
    GIOStatus ioStatus;
    GIOError ioError;
    GQuark ioQuark;
    GHashTableIter iterator;
    GHashTable* table;
    GArray* array;
    GPtrArray* pointerArray;
    GByteArray* byteArray;
    GList* list;
    GListNode* listNode;
    GSList* slist;
    GSListNode* slistNode;
    GQueue* queue;
    GSequence* sequence;
    GSequenceIter* sequenceIter;
    GSequenceIter* insertedIter;
    GTree* tree;
    GUri* uri;
    GUri* baseUri;
    GUri* relativeUri;
    gchar* uriText;
    gchar* relativeText;
    gchar* resolvedText;
    gchar* joinedUri;
    gchar* escaped;
    gchar* unescaped;
    gchar* splitScheme = NULL;
    gchar* splitHost = NULL;
    gchar* splitPath = NULL;
    gint splitPort = -1;
    GOptionContext* optionContext;
    GOptionGroup* optionGroup;
    GTranslateFunc optionTranslate = option_translate;
    gchar* optionName = NULL;
    gchar* optionHelp = NULL;
    gchar optionProgram[] = "tool";
    gchar optionVerboseArg[] = "--verbose";
    gchar optionNameArg[] = "--name";
    gchar optionNameValue[] = "demo";
    gchar optionRest[] = "rest";
    gchar* optionArgv[] = {optionProgram, optionVerboseArg, optionNameArg, optionNameValue, optionRest, NULL};
    gchar** optionArgvPointer = optionArgv;
    gint optionArgc = 5;
    gboolean optionVerbose = FALSE;
    gint tmpFd;
    GOptionEntry optionEntries[] = {
        {"verbose", 'v', G_OPTION_FLAG_NONE, G_OPTION_ARG_NONE, &optionVerbose, "Verbose", NULL},
        {"name", 'n', G_OPTION_FLAG_NONE, G_OPTION_ARG_STRING, &optionName, "Name", "NAME"},
        {NULL, 0, 0, 0, NULL, NULL, NULL},
    };
    gint idleCount = 0;
    gint one = 1;
    gint two = 2;
    gint three = 3;
    gint four = 4;
    guint sourceId;
    gsize length;
    gpointer key;
    gpointer value;
    gpointer treeValue;

    if (copy == NULL || allocated == NULL || signed32 != -1 || unsigned32 != 1 || number <= 1.0)
        return 1;
    allocated = g_renew (gchar, allocated, 8);
    if (allocated == NULL)
        return 1;
    g_clear_pointer (&allocated, g_free);
    ok = g_str_has_prefix (copy, "val") && g_str_is_ascii (copy);
    ok = ok && g_ascii_isdigit ('7') && g_ascii_tolower ('A') == 'a';
    ok = ok && g_strlcpy (buffer, "alpha", sizeof (buffer)) == 5;
    g_free (copy);
    if (!ok)
        return 2;
    joined = g_strjoinv (":", (const char* const*)values);
    if (joined == NULL)
        return 3;
    ok = g_strv_contains ((const char* const*)values, "beta") && g_strv_length ((const char* const*)values) == 2;
    g_free (joined);
    if (!ok)
        return 4;
    splitValues = g_strsplit ("alpha::beta", "::", 0);
    if (splitValues == NULL || g_strv_length ((const char* const*)splitValues) != 2 ||
        strcmp (splitValues[0], "alpha") != 0 || strcmp (splitValues[1], "beta") != 0) {
        g_strfreev (splitValues);
        return 44;
    }
    g_strfreev (splitValues);
    splitValues = g_strsplit_set ("a,b;c", ",;", 0);
    if (splitValues == NULL || g_strv_length ((const char* const*)splitValues) != 3 ||
        strcmp (splitValues[0], "a") != 0 || strcmp (splitValues[1], "b") != 0 ||
        strcmp (splitValues[2], "c") != 0) {
        g_strfreev (splitValues);
        return 45;
    }
    g_strfreev (splitValues);
    lower = g_ascii_strdown ("AbC", -1);
    upper = g_ascii_strup ("AbC", -1);
    if (lower == NULL || upper == NULL || strcmp (lower, "abc") != 0 || strcmp (upper, "ABC") != 0) {
        g_free (lower);
        g_free (upper);
        return 46;
    }
    g_free (lower);
    g_free (upper);
    if (!g_file_set_contents ("clib-compat-file.txt", "file", 4, NULL) ||
        !g_file_get_contents ("clib-compat-file.txt", &fileContents, &fileContentsSize, NULL) ||
        fileContentsSize != 4 || memcmp (fileContents, "file", 4) != 0) {
        g_free (fileContents);
        g_remove ("clib-compat-file.txt");
        return 33;
    }
    g_free (fileContents);
    g_remove ("clib-compat-file.txt");
    tmpName = NULL;
    tmpFd = g_file_open_tmp ("clib-compat-XXXXXX", &tmpName, NULL);
    if (tmpFd < 0 || tmpName == NULL || !g_file_test (tmpName, G_FILE_TEST_EXISTS)) {
        g_free (tmpName);
        return 47;
    }
    if (g_close (tmpFd, NULL) != 0 || g_remove (tmpName) != 0) {
        g_free (tmpName);
        return 48;
    }
    g_free (tmpName);
    path = g_build_filename ("alpha", "beta", NULL);
    if (path == NULL)
        return 5;
    basename = g_path_get_basename (path);
    ok = basename != NULL;
    g_free (basename);
    g_free (path);
    variant = g_variant_new_string ("compat");
    maybe = g_variant_new_format ("ms", NULL);
    if (variant == NULL || maybe == NULL || !g_variant_is_of_type (variant, "s") ||
        g_variant_get_format (maybe, "ms", &maybeChild) != 0 || maybeChild != NULL) {
        g_variant_unref (variant);
        g_variant_unref (maybe);
        return 7;
    }
    g_variant_unref (variant);
    g_variant_unref (maybe);
    boolVariant = g_variant_new_boolean (TRUE);
    intVariant = g_variant_new_int32 (-42);
    uintVariant = g_variant_new_uint32 (42);
    doubleVariant = g_variant_new_double (2.5);
    if (boolVariant == NULL || intVariant == NULL || uintVariant == NULL || doubleVariant == NULL ||
        !g_variant_get_boolean (boolVariant, &boolValue) || !boolValue ||
        !g_variant_get_int32 (intVariant, &intValue) || intValue != -42 ||
        !g_variant_get_uint32 (uintVariant, &uintValue) || uintValue != 42 ||
        !g_variant_get_double (doubleVariant, &doubleValue) || doubleValue != 2.5) {
        g_variant_unref (boolVariant);
        g_variant_unref (intVariant);
        g_variant_unref (uintVariant);
        g_variant_unref (doubleVariant);
        return 49;
    }
    g_variant_unref (boolVariant);
    g_variant_unref (intVariant);
    g_variant_unref (uintVariant);
    g_variant_unref (doubleVariant);
    intVariant = g_variant_new_int32 (0x01020304);
    variantSize = g_variant_get_size (intVariant);
    variantData = g_variant_get_data (intVariant);
    memset (storedVariant, 0, sizeof (storedVariant));
    normalVariant = g_variant_get_normal_form (intVariant);
    swappedVariant = g_variant_byteswap (intVariant);
    if (intVariant == NULL || variantSize == 0 || variantSize > sizeof (storedVariant) || variantData == NULL) {
        g_variant_unref (normalVariant);
        g_variant_unref (swappedVariant);
        g_variant_unref (intVariant);
        return 50;
    }
    g_variant_store (intVariant, storedVariant);
    variantBytes = g_variant_get_data_as_bytes (intVariant);
    if (variantBytes == NULL || memcmp (storedVariant, variantData, variantSize) != 0 ||
        c_bytes_size (variantBytes) != variantSize || !g_variant_is_normal_form (normalVariant) ||
        swappedVariant == NULL) {
        if (variantBytes != NULL)
            c_bytes_unref (variantBytes);
        g_variant_unref (normalVariant);
        g_variant_unref (swappedVariant);
        g_variant_unref (intVariant);
        return 50;
    }
    c_bytes_unref (variantBytes);
    g_variant_unref (normalVariant);
    g_variant_unref (swappedVariant);
    g_variant_unref (intVariant);
    parsedVariant = g_variant_new_parsed ("s%u:%s", 5u, "hello");
    printedVariant = parsedVariant == NULL ? NULL : g_variant_print (parsedVariant, FALSE);
    if (parsedVariant == NULL || printedVariant == NULL || strcmp (printedVariant, "s5:hello") != 0) {
        g_free (printedVariant);
        g_variant_unref (parsedVariant);
        return 51;
    }
    g_free (printedVariant);
    g_variant_unref (parsedVariant);
    strvVariant = g_variant_new_strv ((const gchar* const*)values, 2);
    objvVariant = g_variant_new_objv ((const gchar* const[]){"/alpha", "/beta", NULL}, 2);
    if (strvVariant == NULL || objvVariant == NULL || !g_variant_is_of_type (strvVariant, "as") ||
        !g_variant_is_of_type (objvVariant, "ao"))
        return 19;
    duplicatedValues = g_variant_dup_strv (strvVariant, &duplicatedCount);
    typeString = g_variant_get_type_string (objvVariant);
    if (duplicatedValues == NULL || duplicatedCount != 2 || typeString == NULL || strcmp (typeString, "ao") != 0)
        return 20;
    g_strfreev (duplicatedValues);
    g_free (typeString);
    g_variant_unref (strvVariant);
    g_variant_unref (objvVariant);
    bytestringVariant = g_variant_new_bytestring ("abc");
    if (bytestringVariant == NULL)
        return 24;
    duplicatedBytes = g_variant_dup_bytestring (bytestringVariant, &duplicatedBytesSize);
    if (duplicatedBytes == NULL || duplicatedBytesSize != 3 || memcmp (duplicatedBytes, "abc", 3) != 0) {
        g_free (duplicatedBytes);
        g_variant_unref (bytestringVariant);
        return 25;
    }
    g_free (duplicatedBytes);
    g_variant_unref (bytestringVariant);
    tupleChildren[0] = g_variant_new_format ("b", TRUE);
    tupleChildren[1] = g_variant_new_format ("b", FALSE);
    tupleVariant = c_variant_new_tuple (tupleChildren, 2);
    if (tupleVariant == NULL || g_variant_iter_init (&variantIter, tupleVariant) != 0 ||
        g_variant_iter_next (variantIter, "b", &iterHasValue, &iterBool) != 0 || !iterHasValue || !iterBool ||
        g_variant_iter_loop (variantIter, "b", &iterHasValue, &iterBool) != 0 || !iterHasValue || iterBool)
        return 21;
    g_variant_iter_free (variantIter);
    g_variant_unref (tupleVariant);
    g_variant_unref (tupleChildren[0]);
    g_variant_unref (tupleChildren[1]);
    variantBuilder = c_variant_builder_new_signature ("(sx)");
    if (variantBuilder == NULL || g_variant_builder_add (variantBuilder, "s", "builder") != 0 ||
        g_variant_builder_add_parsed (variantBuilder, "i%d", 9) != 0)
        return 22;
    builderTuple = g_variant_builder_end (variantBuilder);
    g_variant_builder_free (variantBuilder);
    if (builderTuple == NULL || g_variant_get_format (builderTuple, "(sx)", &builderText, &builderInteger) != 0 ||
        builderText.size != 7 || memcmp (builderText.data, "builder", 7) != 0 || builderInteger != 9) {
        g_variant_unref (builderTuple);
        return 23;
    }
    g_variant_unref (builderTuple);
    if (g_log_set_always_fatal (G_LOG_MASK_ERROR) != 0 || g_log_get_always_fatal (&mask) != 0 ||
        mask != G_LOG_MASK_ERROR) {
        return 8;
    }
    array = g_array_sized_new (FALSE, FALSE, sizeof (gint), 2);
    pointerArray = g_ptr_array_new_with_free_func (NULL);
    byteArray = g_byte_array_sized_new (2);
    if (array == NULL || pointerArray == NULL || byteArray == NULL)
        return 9;
    g_array_append_val (array, signed32);
    if (g_array_index (array, gint, 0) != -1)
        return 10;
    g_ptr_array_add (pointerArray, copy);
    if (g_ptr_array_index (pointerArray, 0) != copy)
        return 11;
    g_byte_array_append (byteArray, (const guint8*)"x", 1);
    g_byte_array_set_size (byteArray, 2);
    g_array_unref (array);
    g_ptr_array_unref (pointerArray);
    g_byte_array_unref (byteArray);

    table = g_hash_table_new (g_str_hash, g_str_equal);
    if (table == NULL || g_hash_table_insert (table, (gpointer)"k", (gpointer)"v", NULL) != 0)
        return 12;
    g_hash_table_iter_init (&iterator, table);
    if (!g_hash_table_iter_next (&iterator, &key, &value) || key == NULL || value == NULL)
        return 13;
    g_hash_table_unref (table);

    list = g_list_append (NULL, &one);
    list = g_list_prepend (list, &two);
    listNode = g_list_first (list);
    if (list == NULL || g_list_length (list) != 2 || g_list_node_data (listNode) != &two ||
        g_list_nth_data (list, 1) != &one)
        return 26;
    g_list_free (list);

    slist = g_slist_append (NULL, &one);
    slist = g_slist_prepend (slist, &two);
    slistNode = g_slist_first (slist);
    if (slist == NULL || g_slist_length (slist) != 2 || g_slist_node_data (slistNode) != &two ||
        g_slist_nth_data (slist, 1) != &one)
        return 27;
    g_slist_free (slist);

    queue = g_queue_new ();
    if (queue == NULL || !g_queue_is_empty (queue))
        return 28;
    g_queue_push_head (queue, &one);
    g_queue_push_tail (queue, &two);
    if (g_queue_get_length (queue) != 2 || g_queue_peek_head (queue) != &one || g_queue_pop_tail (queue) != &two)
        return 29;
    g_queue_free (queue);

    sequence = g_sequence_new (NULL);
    if (sequence == NULL)
        return 30;
    insertedIter = g_sequence_append (sequence, &one);
    if (insertedIter == NULL)
        return 30;
    g_sequence_iter_free (insertedIter);
    insertedIter = g_sequence_prepend (sequence, &two);
    if (insertedIter == NULL)
        return 30;
    g_sequence_iter_free (insertedIter);
    sequenceIter = g_sequence_get_begin_iter (sequence);
    if (sequenceIter == NULL || g_sequence_get (sequenceIter) != &two ||
        g_sequence_iter_next (sequenceIter) == NULL || g_sequence_get (sequenceIter) != &one)
        return 31;
    g_sequence_iter_free (sequenceIter);
    g_sequence_free (sequence);

    tree = g_tree_new (compare_int_ptr);
    if (tree == NULL || !g_tree_insert (tree, &three, &four) || g_tree_nnodes (tree) != 1 ||
        !g_tree_lookup_extended (tree, &three, &key, &treeValue) || key != &three || treeValue != &four)
        return 32;
    g_tree_unref (tree);

    optionContext = g_option_context_new ("summary");
    optionGroup = g_option_group_new ("main", "Main", "Main options", NULL, NULL);
    if (optionContext == NULL || optionGroup == NULL ||
        !g_option_group_add_entries (optionGroup, optionEntries) ||
        !g_option_context_set_main_group (optionContext, optionGroup) ||
        !g_option_context_set_description (optionContext, "description") ||
        !g_option_context_set_translate_func (optionContext, optionTranslate, NULL, NULL) ||
        !g_option_context_parse (optionContext, &optionArgc, &optionArgvPointer, NULL) || !optionVerbose ||
        optionName == NULL || strcmp (optionName, "demo") != 0 || optionArgc != 2 ||
        strcmp (optionArgvPointer[1], "rest") != 0 || g_option_context_get_help (optionContext, FALSE, NULL) == NULL)
        return 34;
    optionHelp = g_option_context_get_help (optionContext, FALSE, NULL);
    if (optionHelp == NULL || strstr (optionHelp, "translated summary") == NULL ||
        strstr (optionHelp, "translated description") == NULL || strstr (optionHelp, "--name") == NULL) {
        g_free (optionHelp);
        g_free (optionName);
        g_option_context_free (optionContext);
        return 35;
    }
    g_free (optionHelp);
    g_free (optionName);
    g_option_context_free (optionContext);

    uri = g_uri_parse ("https://example.test:443/a%20b?q=1", G_URI_FLAGS_NONE, NULL);
    uriText = uri == NULL ? NULL : g_uri_to_string (uri);
    if (uri == NULL || uriText == NULL || strcmp (g_uri_get_host (uri), "example.test") != 0 ||
        strcmp (g_uri_get_path (uri), "/a b") != 0 || strcmp (uriText, "https://example.test:443/a%20b?q=1") != 0)
        return 36;
    g_free (uriText);
    g_uri_unref (uri);
    joinedUri = g_uri_join (G_URI_FLAGS_NONE, "https", NULL, "example.test", 443, "/a b", "q=1", NULL);
    if (joinedUri == NULL || strcmp (joinedUri, "https://example.test:443/a%20b?q=1") != 0) {
        g_free (joinedUri);
        return 36;
    }
    g_free (joinedUri);
    escaped = g_uri_escape_string ("a b", NULL, FALSE);
    unescaped = g_uri_unescape_string ("a%20b", NULL);
    if (escaped == NULL || unescaped == NULL || strcmp (escaped, "a%20b") != 0 || strcmp (unescaped, "a b") != 0) {
        g_free (escaped);
        g_free (unescaped);
        return 37;
    }
    g_free (escaped);
    g_free (unescaped);
    if (!g_uri_split ("https://example.test:8443/path", G_URI_FLAGS_NONE, &splitScheme, NULL, &splitHost, &splitPort,
                      &splitPath, NULL, NULL, NULL) ||
        splitScheme == NULL || strcmp (splitScheme, "https") != 0 || splitHost == NULL ||
        strcmp (splitHost, "example.test") != 0 || splitPort != 8443 || splitPath == NULL ||
        strcmp (splitPath, "/path") != 0) {
        g_free (splitScheme);
        g_free (splitHost);
        g_free (splitPath);
        return 38;
    }
    g_free (splitScheme);
    g_free (splitHost);
    g_free (splitPath);
    baseUri = g_uri_parse ("https://example.test/base/dir/file", G_URI_FLAGS_NONE, NULL);
    relativeUri = baseUri == NULL ? NULL : g_uri_parse_relative (baseUri, "../next#frag", G_URI_FLAGS_NONE, NULL);
    relativeText = relativeUri == NULL ? NULL : g_uri_to_string (relativeUri);
    resolvedText = g_uri_resolve_relative ("https://example.test/base/dir/file", "../next#frag", G_URI_FLAGS_NONE,
                                           NULL);
    if (baseUri == NULL || relativeUri == NULL || relativeText == NULL || resolvedText == NULL ||
        strcmp (relativeText, "https://example.test/base/next#frag") != 0 ||
        strcmp (resolvedText, "https://example.test/base/next#frag") != 0) {
        g_free (relativeText);
        g_free (resolvedText);
        if (relativeUri != NULL)
            g_uri_unref (relativeUri);
        if (baseUri != NULL)
            g_uri_unref (baseUri);
        return 42;
    }
    g_free (relativeText);
    g_free (resolvedText);
    g_uri_unref (relativeUri);
    g_uri_unref (baseUri);

    context = g_main_context_new ();
    source = g_idle_source_new (context, idle_cb, &idleCount);
    if (context == NULL || source == NULL)
        return 14;
    sourceId = g_source_get_id (source);
    if (sourceId == 0 || !g_source_set_name (source, "compat-source"))
        return 15;
    g_source_unref (source);
    g_main_context_iteration (context, FALSE);
    if (idleCount != 1)
        return 16;
    g_main_context_unref (context);

    channel = g_io_channel_new_file ("clib-compat-channel.tmp", "w");
    if (channel == NULL)
        return 17;
    if (g_io_channel_write_chars (channel, "ok", 2, &length, NULL) != G_IO_STATUS_NORMAL || length != 2 ||
        g_io_channel_get_encoding (channel, &encoding) != 0 ||
        g_io_channel_set_buffered (channel, FALSE) != 0 || g_io_channel_get_buffered (channel, &buffered) != 0 ||
        buffered || g_io_channel_get_buffer_size (channel) != 0 || condition != G_IO_IN)
        return 18;
    g_io_channel_unref (channel);
    channel = g_io_channel_new_file ("clib-compat-channel.tmp", "r");
    if (channel == NULL)
        return 39;
    ioStatus = g_io_channel_read_chars (channel, buffer, sizeof (buffer), &length, NULL);
    if (ioStatus != G_IO_STATUS_NORMAL || length != 2)
        return 40;
    ioStatus = g_io_channel_read_chars (channel, buffer, sizeof (buffer), &length, NULL);
    if (ioStatus != G_IO_STATUS_EOF || length != 0)
        return 41;
    ioQuark = g_io_channel_error_quark ();
    ioError = g_io_channel_error_from_errno (EINVAL);
    if (ioQuark == 0 || ioError != G_IO_CHANNEL_ERROR_INVAL ||
        g_io_channel_error_from_errno (EPIPE) != G_IO_CHANNEL_ERROR_PIPE)
        return 43;
    g_io_channel_unref (channel);
    g_remove ("clib-compat-channel.tmp");
    return ok ? 0 : 6;
}
