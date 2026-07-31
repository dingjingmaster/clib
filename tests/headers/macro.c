#include <clib/macro.h>

#define C_TEST_SET_PAIR(first, second)                                                                                 \
    C_STMT_START                                                                                                       \
    {                                                                                                                  \
        (first) = 1;                                                                                                   \
        (second) = 2;                                                                                                  \
    }                                                                                                                  \
    C_STMT_END

static void c_test_return_if_ok (int condition, int* marker)
{
    C_RETURN_IF_OK (condition);
    *marker = 1;
}

static void c_test_return_if_fail (int condition, int* marker)
{
    C_RETURN_IF_FAIL (condition);
    *marker = 1;
}

static int c_test_return_val_if_ok (int condition)
{
    C_RETURN_VAL_IF_OK (condition, 7);
    return 3;
}

static int c_test_return_val_if_fail (int condition)
{
    C_RETURN_VAL_IF_FAIL (condition, 11);
    return 5;
}

int main (void)
{
    int   first = 0;
    int   second = 0;
    int   values[] = {1, 2, 3};
    int   loopCount = 0;
    int   failCount = 0;
    int   nullCount = 0;
    int   valueKey = 0;
    int   failValueKey = 0;
    int   nullValueKey = 0;
    int   failValue = 0;
    void* nullValue = NULL;
    int   returnOkMarker = 0;
    int   returnFailMarker = 0;

    if (first == 0)
        C_TEST_SET_PAIR (first, second);
    else
        second = -1;

    while (loopCount++ < 3) {
        C_BREAK_IF_OK (loopCount == 2);
    }

    while (failCount++ < 3) {
        C_BREAK_IF_FAIL (failCount != 2);
    }

    while (nullCount++ < 3) {
        C_BREAK_IF_NULL (nullValue);
    }

    while (1) {
        C_BREAK_VAL_IF_OK (valueKey == 0, valueKey, 7);
    }

    while (1) {
        C_BREAK_VAL_IF_FAIL (failValue != 0, failValueKey, 8);
    }

    while (1) {
        C_BREAK_VAL_IF_NULL (nullValue, nullValueKey, 9);
    }

    c_test_return_if_ok (1, &returnOkMarker);
    c_test_return_if_ok (0, &returnOkMarker);
    c_test_return_if_fail (0, &returnFailMarker);
    c_test_return_if_fail (1, &returnFailMarker);

    return first == 1 && second == 2 && C_HEX_DIGIT (10) == 'A' && C_N_ELEMENTS (values) == 3 &&
                   C_ASCII_IS_UPPER ('A') && C_ASCII_IS_LOWER ('z') && C_ASCII_IS_ALPHA ('m') &&
                   C_ASCII_TO_UPPER ('q') == 'Q' && C_ASCII_TO_LOWER ('R') == 'r' && C_ASCII_IS_SPACE ('\v') &&
                   !C_ASCII_IS_ALPHA ('1') && loopCount == 2 && failCount == 2 && nullCount == 1 && valueKey == 7 &&
                   failValueKey == 8 && nullValueKey == 9 && returnOkMarker == 1 && returnFailMarker == 1 &&
                   c_test_return_val_if_ok (1) == 7 && c_test_return_val_if_ok (0) == 3 &&
                   c_test_return_val_if_fail (0) == 11 && c_test_return_val_if_fail (1) == 5
               ? 0
               : 1;
}
