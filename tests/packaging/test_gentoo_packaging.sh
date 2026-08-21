#!/usr/bin/env sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
makefile="${repo_root}/Makefile"
package_dir="${repo_root}/packaging/gentoo/dev-libs/clib"
ebuild="${package_dir}/clib-0.1.0.ebuild"
metadata="${package_dir}/metadata.xml"

grep -q '^emerge:' "${makefile}"
grep -q '^gentoo-dist:' "${makefile}"
grep -q '^GENTOO_CATEGORY := dev-libs$' "${makefile}"
grep -q '^GENTOO_PN := clib$' "${makefile}"

test -f "${repo_root}/packaging/gentoo/metadata/layout.conf"
test -f "${repo_root}/packaging/gentoo/profiles/repo_name"
test -f "${ebuild}"
test -f "${metadata}"

grep -q '^EAPI=8$' "${ebuild}"
grep -q '^inherit cmake$' "${ebuild}"
grep -q '^DESCRIPTION=' "${ebuild}"
grep -q '^HOMEPAGE=' "${ebuild}"
grep -q '^SRC_URI=' "${ebuild}"
grep -q '^LICENSE=' "${ebuild}"
grep -q '^SLOT="0"$' "${ebuild}"
grep -q 'BUILD_TESTING=OFF' "${ebuild}"
grep -q 'CLIB_BUILD_EXAMPLES=OFF' "${ebuild}"
grep -q 'CLIB_WARNINGS_AS_ERRORS=OFF' "${ebuild}"

bash -n "${ebuild}"
