#ifndef CLIB_PATTERN_H
#define CLIB_PATTERN_H

#include <clib/glob.h>
#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

typedef CGlobPattern CPatternSpec;

C_API CPatternSpec* c_pattern_spec_new (CStringView pattern);
C_API CPatternSpec* c_pattern_spec_copy (const CPatternSpec* pattern);
C_API void          c_pattern_spec_free (CPatternSpec* pattern);
C_API int           c_pattern_spec_match (const CPatternSpec* pattern, CStringView text, bool* matched);
C_API bool          c_pattern_spec_equal (const CPatternSpec* first, const CPatternSpec* second);

C_END_EXTERN_C

#endif
