#include <clib/clib.h>

#include <cstdlib>
#include <cstring>

int main ()
{
    static const char domainText[] = "installed-consumer-cpp";
    std::size_t       result = 0;
    CError*           error = nullptr;
    CBytes*           bytes = nullptr;
    CRefString*       string = nullptr;
    CErrorDomain      domain = C_QUARK_INVALID;
    void*             data = c_malloc (16);

    if (data == nullptr) {
        return 1;
    }
    std::free (data);

    if (c_size_add_checked (20, 22, &result) != 0 || result != 42) {
        return 2;
    }

    domain = c_quark_from_static_string (domainText);
    if (domain == C_QUARK_INVALID || std::strcmp (c_quark_to_string (domain), domainText) != 0) {
        return 3;
    }

    if (c_error_set (&error, domain, 7, "consumer error") != 0) {
        return 4;
    }
    if (!c_error_matches (error, domain, 7) || std::strcmp (c_error_message (error), "consumer error") != 0) {
        c_error_clear (&error);
        return 5;
    }
    c_error_clear (&error);

    bytes = c_bytes_new (domainText, sizeof (domainText) - 1);
    string = c_ref_string_intern (domainText, sizeof (domainText) - 1);
    if (bytes == nullptr || string == nullptr || c_bytes_size (bytes) != c_ref_string_length (string)) {
        if (bytes != nullptr) {
            c_bytes_unref (bytes);
        }
        if (string != nullptr) {
            c_ref_string_unref (string);
        }
        return 6;
    }
    c_bytes_unref (bytes);
    c_ref_string_unref (string);

    return std::strcmp (c_version_string (), C_VERSION_STRING) == 0 ? 0 : 7;
}
