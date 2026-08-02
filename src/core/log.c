#include "log.h"

#include <errno.h>

int c_log_emit (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields, size_t count,
                CLogFunc callback, void* userData)
{
    size_t index;
    if ((domain.data == NULL && domain.size != 0) || (message.data == NULL && message.size != 0) ||
        (count != 0 && fields == NULL) || callback == NULL || level < C_LOG_LEVEL_ERROR || level > C_LOG_LEVEL_DEBUG) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < count; ++index) {
        if (fields[index].name.size == 0 || fields[index].name.data == NULL ||
            (fields[index].value.data == NULL && fields[index].value.size != 0)) {
            errno = EINVAL;
            return -1;
        }
    }
    callback (domain, level, message, fields, count, userData);
    return 0;
}
