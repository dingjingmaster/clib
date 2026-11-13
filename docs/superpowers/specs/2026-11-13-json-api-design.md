# clib JSON API design

## Intent

Add a public C99 JSON API under `src/core` backed by vendored yyjson under
`src/3thrd/yyjson`. The first slice must provide the core operations needed by
callers: parsing, serialization, querying, traversal, and mutation.

## Goals

- Keep yyjson private to the implementation and do not expose yyjson types in
  the public ABI.
- Provide opaque `CJsonDocument` and borrowed `CJsonValue` handles.
- Support JSON objects, arrays, strings, signed/unsigned integers, doubles,
  booleans, and null.
- Parse from length-aware UTF-8 input and serialize to caller-owned clib memory.
- Query object members, array elements, and JSON Pointer paths.
- Traverse object members, array elements, and recursively all descendants.
- Construct and mutate documents: replace the root, set/remove object members,
  append/replace/remove array elements, and create scalar/container values.
- Preserve the project C99/C++ consumer ABI and `errno` failure conventions.

## Non-goals

- Do not expose yyjson structs, allocators, flags, or headers publicly.
- Do not convert JSON values to `CVariant` in this slice.
- Support JSON5 explicitly through a parse option; standard JSON remains the
  default behavior.
- Do not add schema validation, streaming event/SAX parsing, or a separate
  reference-counted value graph.

## Approaches

1. Wrap yyjson's immutable document and copy to a mutable document on demand.
   This keeps parsing fast but makes mutation stateful and complicates handle
   lifetime transitions.
2. Store every document as a yyjson mutable document. Parse through yyjson,
   copy the parsed tree into a mutable document, and expose borrowed values.
   This gives one consistent ownership model for querying, traversal, and
   mutation at the cost of one parse-time tree copy.
3. Convert yyjson into the existing `CVariant` graph. This reuses the Variant
   API but loses JSON-specific object/array semantics and adds conversion and
   numeric-type policy to the public contract.

The implementation uses approach 2. `CJsonDocument` owns one mutable yyjson
document; `CJsonValue` is a borrowed view valid until the document is modified
or freed. Modification functions will document that previously borrowed value
handles may be invalidated.

## Public API shape

The first public header is `src/core/json.h`, installed as
`<clib/json.h>` and included by `<clib/clib.h>`. It will contain:

- document creation/free, parse from `CStringView`, root get/set, and error
  offset/message;
- parse flags including strict standard JSON and explicit JSON5 mode;
- value type predicates and typed getters;
- value constructors for scalar, array, and object values;
- object get/set/remove and object iteration callback;
- array get/size/append/set/remove and array iteration callback;
- JSON Pointer lookup;
- recursive visitor with depth and value callback information;
- serialization to a newly allocated UTF-8 buffer and serialization of a value.

All returned strings and serialized buffers follow the existing clib ownership
rules (`c_free`); values returned from a document are borrowed.

## Integration and validation

- Vendor the pinned yyjson release source and license/notice under
  `src/3thrd/yyjson`.
- Add only yyjson's required source to the clib targets; disable yyjson file
  APIs and non-standard JSON support unless the wrapper needs them.
- Add the public header/source to static/shared targets, install lists, header
  consumer checks, and the dual-linkage test suite.
- Add tests covering standard and JSON5 parse/serialize round-trip, typed
  queries, JSON Pointer, object/array traversal, recursive traversal, mutation,
  invalid input, and borrowed-handle invalidation documentation boundaries.
- Run the JSON tests, header/export checks, project build, CTest, and ASan/UBSan
  when available.

## Risk and compatibility

This is an L3 change with `memory`, `lifecycle`, `public-contract`, `release`,
and `performance-critical` risk labels. The public API must not allow callers
to retain a `CJsonValue` after its document is modified or freed. The wrapper
must also preserve yyjson parse errors and allocation failures instead of
silently accepting malformed input.
