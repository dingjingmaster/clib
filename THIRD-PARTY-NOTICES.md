# Third-party notices

clib statically links the vendored PCRE2 10.47 8-bit Unicode library for its
regular-expression implementation. The upstream source, version digest,
license and binary-redistribution exception are retained in
[`src/3thrd/pcre2/`](src/3thrd/pcre2/), especially [`LICENCE.md`](src/3thrd/pcre2/LICENCE.md)
and [`CLIB-VENDOR.md`](src/3thrd/pcre2/CLIB-VENDOR.md).

Installed packages include both the clib license and the PCRE2 license under
`share/licenses/clib/`.

clib statically links the vendored yyjson 0.13.0 JSON library under
[`src/3thrd/yyjson/`](src/3thrd/yyjson/). yyjson is distributed under the MIT
license; the upstream license text is retained in
[`src/3thrd/yyjson/LICENSE`](src/3thrd/yyjson/LICENSE). The source was obtained
from https://github.com/ibireme/yyjson/releases/tag/0.13.0.
