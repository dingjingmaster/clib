# clib vendor metadata: PCRE2

- Upstream project: PCRE2
- Version: 10.47
- Source: https://github.com/PCRE2Project/pcre2/releases/tag/pcre2-10.47
- Imported archive: `pcre2-10.47.tar.bz2`
- SHA-256: `47fe8c99461250d42f89e6e8fdaeba9da057855d06eb7fc08d9ca03fd08d7bc7`
- License: BSD-3-Clause with the PCRE2 exception; see [`LICENCE.md`](LICENCE.md). JIT sources carry a separate 2-Clause BSD license.

clib builds only the static 8-bit library with Unicode and PIC support. JIT,
16-bit and 32-bit libraries, pcre2grep, shared libraries, and upstream tests
are disabled. The library is linked privately by the regex adapter; PCRE2
symbols are not part of clib's public export list.

To upgrade, import the official release archive into this directory, update
the version and digest above, review the upstream license and build options,
then rerun the full clib validation and installation-consumer tests.
