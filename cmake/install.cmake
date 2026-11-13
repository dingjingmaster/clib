include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

set(CLIB_INSTALL_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/clib")

install(
    TARGETS pcre2-8-static
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
)

install(
    TARGETS clib_static clib_shared
    EXPORT clib-targets
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)

install(
    FILES
        "${PROJECT_BINARY_DIR}/include/clib/ascii.h"
        "${PROJECT_BINARY_DIR}/include/clib/array.h"
        "${PROJECT_BINARY_DIR}/include/clib/base64.h"
        "${PROJECT_BINARY_DIR}/include/clib/byte-array.h"
        "${PROJECT_BINARY_DIR}/include/clib/bytes.h"
        "${PROJECT_BINARY_DIR}/include/clib/charset.h"
        "${PROJECT_BINARY_DIR}/include/clib/stdio.h"
        "${PROJECT_BINARY_DIR}/include/clib/test.h"
        "${PROJECT_BINARY_DIR}/include/clib/checked-math.h"
        "${PROJECT_BINARY_DIR}/include/clib/checksum.h"
        "${PROJECT_BINARY_DIR}/include/clib/hmac.h"
        "${PROJECT_BINARY_DIR}/include/clib/slice.h"
        "${PROJECT_BINARY_DIR}/include/clib/trash-stack.h"
        "${PROJECT_BINARY_DIR}/include/clib/dataset.h"
        "${PROJECT_BINARY_DIR}/include/clib/hook.h"
        "${PROJECT_BINARY_DIR}/include/clib/algorithm.h"
        "${PROJECT_BINARY_DIR}/include/clib/clib.h"
        "${PROJECT_BINARY_DIR}/include/clib/error.h"
        "${PROJECT_BINARY_DIR}/include/clib/environment.h"
        "${PROJECT_BINARY_DIR}/include/clib/path.h"
        "${PROJECT_BINARY_DIR}/include/clib/file.h"
        "${PROJECT_BINARY_DIR}/include/clib/directory.h"
        "${PROJECT_BINARY_DIR}/include/clib/file-mapping.h"
        "${PROJECT_BINARY_DIR}/include/clib/mapped-file.h"
        "${PROJECT_BINARY_DIR}/include/clib/channel.h"
        "${PROJECT_BINARY_DIR}/include/clib/timezone.h"
        "${PROJECT_BINARY_DIR}/include/clib/process.h"
        "${PROJECT_BINARY_DIR}/include/clib/context.h"
        "${PROJECT_BINARY_DIR}/include/clib/main-loop.h"
        "${PROJECT_BINARY_DIR}/include/clib/source.h"
        "${PROJECT_BINARY_DIR}/include/clib/unix.h"
        "${PROJECT_BINARY_DIR}/include/clib/format.h"
        "${PROJECT_BINARY_DIR}/include/clib/glib-compat.h"
        "${PROJECT_BINARY_DIR}/include/clib/glob.h"
        "${PROJECT_BINARY_DIR}/include/clib/pattern.h"
        "${PROJECT_BINARY_DIR}/include/clib/hostname.h"
        "${PROJECT_BINARY_DIR}/include/clib/idna.h"
        "${PROJECT_BINARY_DIR}/include/clib/regex.h"
        "${PROJECT_BINARY_DIR}/include/clib/uri.h"
        "${PROJECT_BINARY_DIR}/include/clib/scanner.h"
        "${PROJECT_BINARY_DIR}/include/clib/shell.h"
        "${PROJECT_BINARY_DIR}/include/clib/markup.h"
        "${PROJECT_BINARY_DIR}/include/clib/key-file.h"
        "${PROJECT_BINARY_DIR}/include/clib/bookmark-file.h"
        "${PROJECT_BINARY_DIR}/include/clib/option.h"
        "${PROJECT_BINARY_DIR}/include/clib/mo.h"
        "${PROJECT_BINARY_DIR}/include/clib/plural.h"
        "${PROJECT_BINARY_DIR}/include/clib/log.h"
        "${PROJECT_BINARY_DIR}/include/clib/assert.h"
        "${PROJECT_BINARY_DIR}/include/clib/system-info.h"
        "${PROJECT_BINARY_DIR}/include/clib/utils.h"
        "${PROJECT_BINARY_DIR}/include/clib/backtrace.h"
        "${PROJECT_BINARY_DIR}/include/clib/variant.h"
        "${PROJECT_BINARY_DIR}/include/clib/variant-type.h"
        "${PROJECT_BINARY_DIR}/include/clib/variant-builder.h"
        "${PROJECT_BINARY_DIR}/include/clib/variant-dict.h"
        "${PROJECT_BINARY_DIR}/include/clib/variant-iterator.h"
        "${PROJECT_BINARY_DIR}/include/clib/variant-serialize.h"
        "${PROJECT_BINARY_DIR}/include/clib/json.h"
        "${PROJECT_BINARY_DIR}/include/clib/spin-lock.h"
        "${PROJECT_BINARY_DIR}/include/clib/atomic.h"
        "${PROJECT_BINARY_DIR}/include/clib/bit-lock.h"
        "${PROJECT_BINARY_DIR}/include/clib/bit.h"
        "${PROJECT_BINARY_DIR}/include/clib/mutex.h"
        "${PROJECT_BINARY_DIR}/include/clib/cond.h"
        "${PROJECT_BINARY_DIR}/include/clib/rec-mutex.h"
        "${PROJECT_BINARY_DIR}/include/clib/rw-lock.h"
        "${PROJECT_BINARY_DIR}/include/clib/timer.h"
        "${PROJECT_BINARY_DIR}/include/clib/date.h"
        "${PROJECT_BINARY_DIR}/include/clib/date-time.h"
        "${PROJECT_BINARY_DIR}/include/clib/debug.h"
        "${PROJECT_BINARY_DIR}/include/clib/time-zone.h"
        "${PROJECT_BINARY_DIR}/include/clib/path-buf.h"
        "${PROJECT_BINARY_DIR}/include/clib/wakeup.h"
        "${PROJECT_BINARY_DIR}/include/clib/poll.h"
        "${PROJECT_BINARY_DIR}/include/clib/once.h"
        "${PROJECT_BINARY_DIR}/include/clib/async-queue.h"
        "${PROJECT_BINARY_DIR}/include/clib/tls.h"
        "${PROJECT_BINARY_DIR}/include/clib/thread.h"
        "${PROJECT_BINARY_DIR}/include/clib/thread-pool.h"
        "${PROJECT_BINARY_DIR}/include/clib/time.h"
        "${PROJECT_BINARY_DIR}/include/clib/forward-list.h"
        "${PROJECT_BINARY_DIR}/include/clib/slist.h"
        "${PROJECT_BINARY_DIR}/include/clib/hash-table.h"
        "${PROJECT_BINARY_DIR}/include/clib/hash-iterator.h"
        "${PROJECT_BINARY_DIR}/include/clib/list.h"
        "${PROJECT_BINARY_DIR}/include/clib/macro.h"
        "${PROJECT_BINARY_DIR}/include/clib/memory.h"
        "${PROJECT_BINARY_DIR}/include/clib/node.h"
        "${PROJECT_BINARY_DIR}/include/clib/pointer-array.h"
        "${PROJECT_BINARY_DIR}/include/clib/quark.h"
        "${PROJECT_BINARY_DIR}/include/clib/queue.h"
        "${PROJECT_BINARY_DIR}/include/clib/random.h"
        "${PROJECT_BINARY_DIR}/include/clib/uuid.h"
        "${PROJECT_BINARY_DIR}/include/clib/utf8.h"
        "${PROJECT_BINARY_DIR}/include/clib/unicode.h"
        "${PROJECT_BINARY_DIR}/include/clib/rc-box.h"
        "${PROJECT_BINARY_DIR}/include/clib/ref-count.h"
        "${PROJECT_BINARY_DIR}/include/clib/ref-string.h"
        "${PROJECT_BINARY_DIR}/include/clib/sequence-iterator.h"
        "${PROJECT_BINARY_DIR}/include/clib/sequence.h"
        "${PROJECT_BINARY_DIR}/include/clib/string-util.h"
        "${PROJECT_BINARY_DIR}/include/clib/strv-builder.h"
        "${PROJECT_BINARY_DIR}/include/clib/string-view.h"
        "${PROJECT_BINARY_DIR}/include/clib/string.h"
        "${PROJECT_BINARY_DIR}/include/clib/string-chunk.h"
        "${PROJECT_BINARY_DIR}/include/clib/string-array.h"
        "${PROJECT_BINARY_DIR}/include/clib/string-pool.h"
        "${PROJECT_BINARY_DIR}/include/clib/tree-iterator.h"
        "${PROJECT_BINARY_DIR}/include/clib/tree.h"
        "${PROJECT_BINARY_DIR}/include/clib/types.h"
        "${PROJECT_BINARY_DIR}/include/clib/utility.h"
        "${PROJECT_BINARY_DIR}/include/clib/version.h"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/clib"
)

install(
    FILES "${PROJECT_BINARY_DIR}/include/clib/generated/unicode-script-enum.h"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/clib/generated"
)

configure_package_config_file(
    "${CMAKE_CURRENT_LIST_DIR}/config.cmake.in"
    "${PROJECT_BINARY_DIR}/clib-config.cmake"
    INSTALL_DESTINATION "${CLIB_INSTALL_CMAKEDIR}"
)
write_basic_package_version_file(
    "${PROJECT_BINARY_DIR}/clib-config-version.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
)

install(
    EXPORT clib-targets
    FILE clib-targets.cmake
    NAMESPACE clib::
    DESTINATION "${CLIB_INSTALL_CMAKEDIR}"
)
install(
    FILES
        "${PROJECT_BINARY_DIR}/clib-config.cmake"
        "${PROJECT_BINARY_DIR}/clib-config-version.cmake"
    DESTINATION "${CLIB_INSTALL_CMAKEDIR}"
)

install(
    FILES
        "${PROJECT_SOURCE_DIR}/LICENSE"
        "${PROJECT_SOURCE_DIR}/src/3thrd/pcre2/LICENCE.md"
        "${PROJECT_SOURCE_DIR}/src/3thrd/unicode-idna/NOTICE.md"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/clib"
)
