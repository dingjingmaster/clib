EAPI=8

inherit cmake

DESCRIPTION="ISO C99 foundational C library with a stable C ABI"
HOMEPAGE="https://github.com/dingjingmaster/clib"
SRC_URI="https://github.com/dingjingmaster/clib/archive/refs/tags/v${PV}.tar.gz -> ${P}.tar.gz"

LICENSE="LGPL-2.1+ BSD Unicode-DFS-2016"
SLOT="0"
KEYWORDS="~amd64"
RESTRICT="test"

src_configure() {
    local mycmakeargs=(
        -DBUILD_TESTING=OFF
        -DCLIB_BUILD_EXAMPLES=OFF
        -DCLIB_WARNINGS_AS_ERRORS=OFF
    )

    cmake_src_configure
}
