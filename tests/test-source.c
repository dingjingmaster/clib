#include <clib/context.h>
#include <clib/source.h>

#include <assert.h>
#include <stdint.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <unistd.h>
#endif

static bool repeat_three_times (void* userData)
{
    int* count = (int*)userData;

    ++*count;
    return *count < 3;
}

static bool unexpected (void* userData)
{
    int* count = (int*)userData;

    ++*count;
    return false;
}

int main (void)
{
    CContext* context;
    CSource*  source;
    int       count = 0;

    context = c_context_new ();
    assert (context != NULL);
    source = c_source_new_idle (context, repeat_three_times, &count);
    assert (source != NULL);
    assert (c_context_iteration (context, false));
    assert (c_context_iteration (context, false));
    assert (c_context_iteration (context, false));
    assert (count == 3);
    assert (c_source_destroy (source));
    assert (c_source_destroy (NULL));
    source = c_source_new_timeout (context, 1, unexpected, &count);
    assert (source != NULL);
    assert (c_context_iteration (context, true));
    assert (count == 4);
    assert (c_source_destroy (source));
    source = c_source_new_timeout (context, 20, unexpected, &count);
    assert (source != NULL);
    assert (c_source_destroy (source));
    assert (!c_context_iteration (context, false));
    source = c_source_new_idle (context, unexpected, &count);
    assert (source != NULL);
    assert (c_source_destroy (source));
    assert (c_context_iteration (context, false));
    assert (count == 4);
    {
#if defined(_WIN32)
        HANDLE readHandle;
        HANDLE writeHandle;
        HANDLE writableHandle;
        DWORD  written;
#else
        int     descriptors[2];
        ssize_t written;
#endif

#if defined(_WIN32)
        assert (CreatePipe (&readHandle, &writeHandle, NULL, 0));
        written = 0;
        assert (WriteFile (writeHandle, "x", 1, &written, NULL));
        source = c_source_new_readable (context, (intptr_t)readHandle, unexpected, &count);
#else
        assert (pipe (descriptors) == 0);
        written = write (descriptors[1], "x", 1);
        assert (written == 1);
        source = c_source_new_readable (context, descriptors[0], unexpected, &count);
#endif
        assert (source != NULL);
        assert (c_context_iteration (context, true));
        assert (count == 5);
        assert (c_source_destroy (source));
#if defined(_WIN32)
        writableHandle = CreateEventA (NULL, TRUE, TRUE, NULL);
        assert (writableHandle != NULL);
        source = c_source_new_writable (context, (intptr_t)writableHandle, unexpected, &count);
#else
        source = c_source_new_writable (context, descriptors[1], unexpected, &count);
#endif
        assert (source != NULL);
        assert (c_context_iteration (context, true));
        assert (count == 6);
        assert (c_source_destroy (source));
#if defined(_WIN32)
        CloseHandle (writableHandle);
        CloseHandle (readHandle);
        CloseHandle (writeHandle);
#else
        close (descriptors[0]);
        close (descriptors[1]);
#endif
    }
    assert (c_context_free (context));
    return 0;
}
