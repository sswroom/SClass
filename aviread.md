# AVIRead and Component Details

## UTF-8 string types

The framework's UTF-8 string views store a pointer `v` and a byte length
`leng`; the length excludes any trailing null. Views do not own their backing
storage, which must remain valid while they are used.

- `Text::CStringNZ` is a non-null, read-only view that need not be
  null-terminated. It derives from `Text::StringBase<const UTF8Char>`.
- `Text::CStringOptNZ` is a nullable, read-only view that need not be
  null-terminated. `SetTo` outputs a `CStringNZ` view when non-null, while
  `Or` and `OrEmpty` return `CStringNZ` views. Its `FromPtr` method scans a
  non-null input for a terminator to determine its length.
- `Text::CStringZ` derives from `CStringNZ` and represents a null-terminated
  view. Its pointer-and-length constructor requires `v[leng]` to be null; it
  does not check this condition. `CSTR("text")` creates a `CStringZ`.
  `CStringZ::FromPtr` finds the length by scanning a null-terminated string.
  `Text::CStringNN` is an alias for `CStringZ`.
- `Text::CString` is a nullable read-only view. When non-null, it should be
  null-terminated at `v[leng]`. Its pointer-and-length constructor does not
  check termination. `SetTo` outputs a `CStringZ` view when non-null, while
  `Or` and `OrEmpty` return `CStringZ` views.
- `Text::PString` is a mutable view over UTF-8 storage. `Text::String` derives
  from it and owns reference-counted storage; use `Clone` and `Release` to
  manage shared references. `Text::StringBuilderUTF8` owns a growable buffer
  for constructing strings; views into it can be invalidated by changes.

`CSTRP(start, end)` creates a bounded `CStringNZ` view and does not establish
null termination. `CSTRZP(start, end)` creates a `CStringZ` view using
`end - start` as its length; the caller must ensure `end` points to the null
terminator. The macro does not check this. On a `CStringZ`, `Substring` and
`LTrim` retain the terminator and return `CStringZ`; `SubstringNoZ` and
`TrimNZ` return `CStringNZ` because their result may end before the terminator.

Integer-conversion methods on `StringBase` use the length-bounded `C`
parsers described below. This applies to `CStringNZ`, `CStringZ`, `PString`,
and `String`, including `ToNInt32` and the fail-value overloads `ToUInt16S`
and `ToUInt32S`. UTF-8 string builders also use their stored length.
Value-returning conversions are decimal-only; `Bool` conversions and
`ToNInt32` additionally support `0x`. Signed conversions validate the
destination range. These rules also apply to null-terminated string objects;
the standalone null-terminated parsing functions remain unchanged.

`StringBase` comparisons (`CompareTo`, `CompareToICase`, `CompareToFast`),
double and Boolean conversions, hexadecimal conversions, `HasUpperCase`,
and `CountChar` also use bounded implementations. Concatenation methods
write a terminator to their output but do not require terminated input.

All `StringBase::IndexOfICase` overloads now pass both lengths to
`Text::StrIndexOfICaseC(array, byteLength, needle, needleLength)`.
Neither input requires termination; embedded NULs are compared as data.
The search folds ASCII `a`-`z` to uppercase, returns the first matching byte
offset or `INVALID_INDEX`, and returns zero for an empty needle.
[TestMyString](main/Test/Text/TestMyString.cpp) covers these cases, including
unterminated arrays, explicit length boundaries, and non-ASCII bytes.

`StringBase::ContainChars` accepts a length-bearing character-set view and
passes both lengths to `StrContainCharsC`. Neither the source nor the
character set needs termination. No current instance operation on
`StringBase` or `CStringNZ` requires null-terminated input.

`CStringNZ::FromPtr` intentionally accepts a null-terminated source and scans
for its length; this is by design, not a limitation of bounded views.
For non-null-terminated storage, use `CStringNZ(array, byteLength)` directly.
Its substring and trimming operations retain explicit lengths without
requiring or adding a terminator.

### Length-bounded hexadecimal byte decoding

`Text::StrHex2BytesC(array, byteLength, output)` decodes hexadecimal pairs,
skipping spaces between bytes. `StrHex2BytesSC(array, byteLength, output,
separator)` uses a caller-specified separator instead. Separators are skipped
only before a pair, not between its two digits; hexadecimal digits take
precedence over the separator. Both forms accept uppercase and lowercase
digits, require no terminator, and return the number of bytes written.
Invalid input stops decoding and retains the complete bytes already written;
embedded NULs are invalid unless used as the separator between bytes.

For compatibility, an unpaired hex digit at the end of the supplied range
emits `0x63` (`'c'`), matching the original decoders. The output buffer must
have room for the decoded bytes, including this legacy trailing byte;
`(byteLength / 2) + (byteLength & 1)` bytes is sufficient. The original
null-terminated functions are unchanged. `StringBase::Hex2Bytes` uses
`StrHex2BytesC` with the stored length.

### Length-bounded hexadecimal integer conversion

[Text/MyString.h](header/Text/MyString.h) provides `Text::StrHex2Int16VC`,
`StrHex2Int32VC`, and `StrHex2Int64VC`, plus the unsigned wrappers
`StrHex2UInt16VC`, `StrHex2UInt32VC`, and `StrHex2UInt64VC`.
Each takes `(array, byteLength, outValue)` and returns `Bool`.
The readable input range need not be null-terminated.

Only hexadecimal digits (`0`-`9`, `a`-`f`, `A`-`F`) are accepted.
Empty input, signs, whitespace, `0x` prefixes, and embedded NULs are rejected.
The maximum lengths are 4, 8, and 16 digits for 16-, 32-, and 64-bit values,
respectively; leading zeros count toward these limits.
Output is written only on success and remains unchanged on failure.

These functions decode the full bit pattern rather than a signed magnitude:
`ffff` yields `-1` through `StrHex2Int16VC` and `65535` through
`StrHex2UInt16VC`. The original null-terminated APIs are unchanged.

[TestMyString](main/Test/Text/TestMyString.cpp) covers signed and unsigned
boundaries, mixed case, length limits, unterminated slices, invalid input,
empty-input rejection, and unchanged output on failure.

### Length-bounded integer conversion

[Text/MyString.h](header/Text/MyString.h) provides `Text::StrToUInt8C`,
`StrToUInt16C`, `StrToUInt32C`, `StrToUInt64C`, `StrToUIntOSC`,
`StrToInt16C`, `StrToInt32C`, `StrToInt64C`, and `StrToIntOSC`.
The 64-bit APIs require `HAS_INT64`; the OS-sized APIs use the native
`UIntOS` or `IntOS` range.

Each API takes a UTF-8 array and a byte length, excluding any terminator.
The supplied range must be readable, but need not be null-terminated.
Decimal digits are accepted; signed forms also allow a leading `-`.
The `Bool` overloads additionally accept a lowercase `0x` prefix followed
by hexadecimal digits (`0`-`9`, `a`-`f`, or `A`-`F`), including signed
inputs such as `-0x80`. At least one digit must follow the prefix, and the
value must fit the destination type. `0X`, whitespace, `+`, and embedded
nulls are invalid. Value-returning overloads remain decimal-only.

The `Bool` overload takes an `OutParam` and writes it only on success.
The value-returning overload returns zero on failure, so use the `Bool`
form when zero must be distinguished from invalid input:

```cpp
UInt16 value;
if (Text::StrToUInt16C(view.v, view.leng, value))
{
    // Use value.
}
```

Empty unsigned input succeeds with zero. Empty signed input and a lone `-`
are invalid. For types other than `UInt32`, the parsers check the destination
range before accumulation, including signed minimum values. `StrToUInt32C`
retains its earlier decimal overflow check, which does not detect every
overflow; its `Bool` hexadecimal path checks the full destination range.
The original null-terminated APIs are unchanged.

The shared decimal parser uses the supplied length to accumulate an initial
digit count that is guaranteed to fit without per-digit overflow checks.
Remaining digits use full range checks; leading zeros and longer bounded
inputs remain supported.

[TestStrToUInt32Speed](main/Test/Text/TestStrToUInt32Speed.cpp) prints median
nanoseconds per call for the null-terminated and length-bounded `UInt32`
and `Int32` value-returning parsers. Unsigned inputs have 1, 2, 5, 9, and
10 digits; signed inputs include zero, positive and negative numbers, and
both signed limits. Additional `0x` inputs compare the `Bool` overloads,
including mixed-case digits and signed limits. The program labels the
overload being measured, alternates measurement order, and verifies result
checksums against known values. It is not part of the silent self-test suite.
Build and run it from the default Linux build directory:

```sh
cd build/Linux_dbg_x64
smake TestStrToUInt32Speed
./bin/TestStrToUInt32Speed
```

The length is already available during measurement; finding it first would
add another scan. Native timings depend on compiler settings and hardware;
equal Valgrind instruction counts do not guarantee equal execution time.

### Length-bounded floating-point conversion

`Text::StrToDoubleC(array, byteLength, outValue)` parses without requiring
a terminator, leaves output unchanged on failure, and rejects embedded NULs.
It follows `StrToDouble` syntax: an optional leading `-`, decimal digits,
and an optional decimal point. An `e` or `E` exponent is supported only
after a decimal point, with an optional exponent sign. Existing permissive
cases, such as empty input as zero and an empty exponent as zero, are retained.
Exponent magnitudes above `2147483647` are rejected to avoid integer overflow.
`StringBase::ToDouble`, `ToDoubleOr`, and `ToDoubleOrNAN` use `StrToDoubleC`
with the stored length.

The standalone [TestStrToDoubleSpeed](main/Test/Text/TestStrToDoubleSpeed.cpp)
compares Bool overloads for integer, fractional, negative, and exponent
inputs. It alternates order across nine samples and checks known results.
It is not part of the silent self-test suite:

```sh
cd build/Linux_dbg_x64
smake TestStrToDoubleSpeed
./bin/TestStrToDoubleSpeed
```

### Length-bounded natural comparison

`Text::StrCompareC(a, aLength, b, bLength)` and `StrCompareICaseC` return
`-1`, `0`, or `1` using natural ordering, like the original null-terminated
comparators. Digit runs compare numerically, so `file2` precedes `file10`;
leading zeros do not affect their numeric value. The case-insensitive form
folds ASCII `a`-`z` to uppercase, without Unicode case folding.

Inputs need not be terminated. Embedded NUL bytes are compared as data.
Numeric runs of any length are compared without integer overflow; this may
differ from the original comparators for runs overflowing their accumulator.
After skipping leading zeros, significant digits are compared in a single
paired scan; a longer run takes precedence over its first differing digit.
`StrCompareFastC` remains the separate bytewise lexicographic comparator.
`StringBase::CompareTo` and `CompareToICase` use these bounded comparators;
`CompareToFast` remains bounded and bytewise.

[TestStrCompareSpeed](main/Test/Text/TestStrCompareSpeed.cpp) compares both
forms with the null-terminated functions using equal strings, early and late
differences, numeric runs, leading zeros, and mixed case, including
`file123456789a` versus `file123456789b`. It alternates order,
checks expected results, and prints median timings; it is not a self-test:

```sh
cd build/Linux_dbg_x64
smake TestStrCompareSpeed
./bin/TestStrCompareSpeed
```

## Java Spring controller export

The Java Spring controller list can be saved as CSV (`.csv`, the default) or
a Markdown table (`.md`) from its Save dialog. A `.csv` or `.md` filename
extension selects the format, ignoring case; otherwise the selected dialog
filter is used. Both formats contain Path, Request Method, Return Type,
Source File, and Declaration Name.

`Text::Builder::MDTableBuilder` appends a Markdown table to a UTF-8 string
builder. Call `AppendHeader` once, followed by `AppendRow` for each data row,
using the same number of columns. Cell text is escaped for Markdown and HTML;
line breaks within cells become `<br>`.

## DBUtil SQL string literals

[DB::DBUtil](header/DB/DBUtil.h) provides SQL formatting helpers for string,
numeric, date, binary and geometry values, as well as column names and types.
`SDBStr` formats a non-null `Text::CStringZ` as a SQL string literal for the
selected `DB::SQLType`. It processes the view's byte length, including embedded
NUL bytes. It writes a terminating NUL and returns a pointer to that terminator.
`SDBStrLeng` returns the number of output bytes excluding the terminator; the
caller must provide at least that many bytes plus one.

`SDBStrOpt` and `SDBStrOptLeng` accept a nullable `Text::CString`; a null
view produces the SQL literal `NULL`. An empty non-null view produces an empty
quoted string instead.

SQL Server strings use an `N` prefix and doubled apostrophes. SQLite, Access,
and PostgreSQL also double apostrophes. MySQL variants use backslash escapes,
including `\0` for embedded NUL; other dialects replace embedded NUL with `?`.
The MySQL variant replaces four-byte UTF-8 sequences with `?`, while
`MySQLU8MB4` preserves them.

These helpers do not fully validate UTF-8: malformed multibyte sequences can
consume an apostrophe without escaping it. MySQL backslash escapes also depend
on the server's SQL mode. Prefer parameterized queries for untrusted input.
[TestDBUtil](main/Test/DB/TestDBUtil.cpp) covers output and reported lengths
across SQL types, including quotes, embedded NULs, and multibyte text.

## Database geometry verification

In DB Manager, right-click a schema and select **Verify Geometries**, then
press **Verify**. PostgreSQL with PostGIS, MySQL with spatial functions, and
SQL Server geometry and geography columns are supported. To check a File
Geodatabase directly, drag its `.gdb` directory into DB Manager and select
**Verify Geometries** on its schema entry.

The results list invalid geometries and line or area measurements with missing
or zero references, or absolute percentage differences above the entered
threshold (10.0% by default) from `Shape_Length` or `Shape_Area`. The threshold
must be a non-negative decimal number. Null geometries are skipped; missing
OBJECTIDs are noted on problem records. SQL Server and MySQL use native
measurements, including the spatial reference system's units. MySQL point
counts are shown only for LineStrings. PostgreSQL also reports non-finite
measurements and linearizes polygon curves with a 0.001-radian maximum angle
for area and validity checks. A database error leaves the results incomplete.

File-backed sources, including File Geodatabases, use a limited scan: planar
line lengths and polygon areas are compared, and undecodable or unsupported
geometries are reported. Curves are linearized before measurement, so their
measurements are approximate; conversion failures are reported. This scan does
not check geometry validity and cannot reliably detect read errors, so its
status explicitly warns about both limitations.

## Parser engine

AVIRead uses a registration-based parser engine implemented by `Parser::ParserList`
and populated by `Parser::FullParserList`. Each parser is added to one of two
collections: file parsers recognize and open stream data, while object parsers
convert an already parsed object into another supported object or parser type.
The full list registers the format-specific parsers and object converters used
by AVIRead and other applications.

For a file, the engine first reads up to 512 bytes as a header and records the
data size and optional containing `IO::PackageFile`. It invokes file parsers in
registration order and returns the first `IO::ParsedObject` accepted by
`ParseFileHdr`. Parsers may identify a format from signatures or text, create a
package containing named or nested entries, or return an intermediate object
for further processing. An empty stream or a stream with no matching parser
returns no result.

When parsing for a specific `IO::ParserType`, the engine passes that target type
to every file parser. If the first result is not the requested type, it can
apply object parsers iteratively to convert the result. Parsing stops at the
requested type; `ReadingDB` also accepts a converted `MapLayer`. `IO::ParserType`
distinguishes common results such as packages, images, media, text documents,
maps, workbooks, PDF documents, fonts, and models.

An object parser returns a different `IO::ParsedObject` when it successfully
converts the input. It returns `nullptr` if conversion fails or is not needed;
it must not return the input object unchanged.

### SQL dump files

`Parser::FileParser::SQLParser` recognizes `.sql` files and infers MySQL or
MariaDB from the corresponding dump header comment. Callers can set a default
SQL dialect when the file has no recognized header. A `ReadingDB` parse request
returns a `SQLFileDB` containing the parsed tables and insert statements.

The MySQL parser handles `CREATE TABLE IF NOT EXISTS`, `ENUM` and `SET` value
lists, `JSON` and plain `TINYINT` columns, nullable columns, generated-column
expressions, primary-key sort directions, `INSERT IGNORE`, and lock/unlock
statements. It recognizes the table options `ENGINE`, `AUTO_INCREMENT`,
`DEFAULT CHARSET`, `COLLATE`, `ROW_FORMAT`, `COMMENT`, and `STATS_PERSISTENT`;
the latter accepts `DEFAULT`, `0`, or `1`. Unknown table options fail parsing
rather than being silently skipped. Generated-column expressions and their
`VIRTUAL` or `STORED` attributes are consumed but are not modeled as computed
columns. [TestSQLParser](main/Test/Parser/TestSQLParser.cpp) covers these
MySQL cases, including rejection of an unknown table option.

The parser list also propagates shared services to all registered parsers,
including the code page, encoding factory, map manager, web browser, draw engine,
TCP/TLS services, ArcGIS projection parser, logging, and progress handling.
Before and after a package is loaded, these services let parsers decode nested
resources relative to their package context. The same list supplies file-dialog
filters through `PrepareSelector`, so supported extensions and package formats
match the parsers that are actually registered.

Registered parsers and object converters own themselves and are deleted with
the parser list. Individual parsing results are returned as `NN<IO::ParsedObject>`
objects and remain owned by the caller or viewer that releases them. Package
parsers likewise provide package objects whose lifetime is managed by the caller
and which expose stream data or nested objects without copying unrelated data.

## ArcMap MXD documents

The MXD parser reads the embedded map coordinate system and opens referenced
File Geodatabase workspaces. If a saved Windows workspace path is unavailable,
it tries a workspace with the same name beside the MXD. Each opened geodatabase
is imported as a group containing its feature classes; the complete workspace
is loaded rather than filtering to the MXD's referenced classes.

This is limited support: MXD layer order and group hierarchy, visibility,
symbology, labels, scale ranges, layout and data-frame properties are not
retained. Non-geodatabase sources are skipped. If no referenced geodatabase can
be opened, the parser can still return the map coordinate system with no layers.
The embedded `Maps` stream is limited to 512 MiB.

## GTKDrawEngine

GTKDrawEngine uses PangoCairo for text shaping and font fallback; its
development files must be available through `pkg-config`. In the Linux debug
build, run `smake GTKDrawEngineTest` and `./bin/GTKDrawEngineTest` for its
headless text-rendering regression test.

## OpenSSL compatibility

The OpenSSL engine supports legacy OpenSSL 0.9.8 as well as newer releases.
OpenSSL 0.9.8 is obsolete and insecure; use a supported OpenSSL release where
possible. On 0.9.8, TLS 1.1, TLS 1.2, DTLS 1.2, ALPN and TLS-specific RSA
padding are unavailable, and ECDSA key generation requires OpenSSL 3.0 or
later. Requests for unavailable protocol versions fail engine initialization.

Run `smake TestSignature` and `smake TestSignatureEC`, then run the
corresponding programs in `bin/`, to test RSA and EC signatures and keys.

## PDF parser tests

In the Linux debug build, run `smake PDFParserTest` followed by
`./bin/PDFParserTest --self-test` to run the synthetic PDF regression tests.
Running without arguments scans the configured local PDF corpus.

Raw ICCBased PDF images support RGB matrix/TRC profiles with default component
ranges and Decode arrays, at 1, 2, 4, 8, or 16 bits per component. Samples
are stored as 8-bit RGB. Other ICCBased profiles or non-default ranges and
Decode arrays are reported as unsupported rather than being silently
misinterpreted.

## GGUF model information

AVIRead can open little-endian GGUF version 2 and 3 files and display their
metadata and tensor descriptors without loading tensor data. Metadata arrays
show their first 32 elements and long strings are abbreviated; very large
reports are also truncated. Tensor types not recognized by the viewer are
shown by numeric ID. This is an information viewer, not a validation of tensor
contents or tensor byte lengths.

Run `smake GGUFModelTest` and `./bin/GGUFModelTest` in the Linux debug build to
run the GGUF regression test.

## FBX models

AVIRead imports binary and ASCII FBX mesh instances using the vendored ufbx
0.17.1 library. Polygons are triangulated and node and geometric transforms are
applied. Diffuse/base-color image textures, per-triangle UVs, and wrap modes are
stored in Model3D. Embedded and relative image files are decoded using the
registered image parsers; texture status records missing or unsupported images
and decoding failures. UVs retain the FBX convention with texture transforms
applied. Model3D owns the decoded images. The viewer renders textures in Vulkan
and in its software fallback, using repeat or clamp wrapping and nearest-neighbor
sampling. Partially transparent Vulkan textures are blended in mesh order.
Other material properties, animation, skinning, and non-mesh objects are not
imported. Files larger than 512 MiB are not loaded.
Platforms that cannot build ufbx can set `NO_UFBX := 1` in `optional.cfg`;
FBX is then unsupported. Run `smake TestFBXParser` and
`./bin/TestFBXParser` in the Linux debug build for the parser regression test.

## glTF models

AVIRead imports static glTF 2.0 `.gltf` and `.glb` scenes as Model3D triangles, applying
node transforms and converting Y-up coordinates to Z-up. Triangle lists, strips
and fans, indexed or non-indexed geometry, and base-color textures are supported.
Buffers and PNG/JPEG images may be relative files or base64 data URIs; images
may also use buffer views. Texture UVs are converted to a bottom-left origin.
The model records missing or undecodable images as texture status values.
`KHR_materials_unlit` is supported by the model's unlit base-color rendering.
Draco-compressed indexed triangle lists (`KHR_draco_mesh_compression`) and
2D ETC1S or UASTC KTX2 base-color textures (`KHR_texture_basisu`), including
Zstandard supercompression, are decoded using vendored sources. Draco's decoded
topology is authoritative; inconsistent accessor counts produce a warning.

Sparse accessors, skinning, morph targets, unsupported required extensions, mirrored texture
wrapping, texture coordinate sets other than TEXCOORD_0, texture transforms and
non-triangle primitives are not supported. External resource URIs must be
relative paths without parent-directory components. Animation and other material
properties are not imported. Files and individual buffers are limited to
512 MiB. Run `smake TestGLTFParser` and `./bin/TestGLTFParser` in the Linux
debug build for the parser regression test.

Version 1 `.b3dm` containers with embedded GLB 2.0 scenes can also be opened as
Model3D objects. Explicit PackageFile parsing still exposes the original GLB
payload. Feature and batch tables are skipped; per-feature metadata and
`RTC_CENTER` positioning are not imported. The glTF parser regression test also
covers B3DM import and package extraction.

The vendored decoders are Draco 1.5.9 (upstream tag commit
`554628821c3448319d7d4ae48db170b8c63e1aaf`) and Basis Universal 1.60
(`323239a6a5ffa57d6570cfc403be99156e33a8b0`). Their Apache-2.0 licenses are
retained under `ThirdParty/`; the bundled Zstandard decoder retains its license.
They build directly with smake without system Draco/KTX libraries or a separate
CMake build. The Draco decoder retains its original upstream `.cc` filenames.
Basis has local fixes for typed 64-bit shifts with newer GCC and big-endian
detection. The parser test contains synthetic Draco, ETC1S and UASTC/Zstandard
fixtures, including UVs, transformed bounds and decoded texture pixels.

## Wavefront OBJ models

AVIRead imports static `.obj` faces as Model3D triangles, preserving coordinates,
winding and bottom-left UVs. Positive and negative position, UV and normal
indices, homogeneous vertices, object/group boundaries, and simple concave
polygons of up to 1024 corners are supported. Normals are validated but are not
stored; smoothing, material colors and other shading properties are not imported.
Lines, points, free-form geometry and unknown OBJ directives are rejected.

MTL `map_Kd` diffuse textures are decoded by the registered image parsers.
Texture paths are relative to the MTL file; libraries are relative to the OBJ.
Paths must stay within the package/directory and cannot contain parent-directory
components. `./` components and texture filenames containing spaces are supported.
`mtllib` accepts whitespace-separated library names. Repeat wrapping is the
default; `-clamp on/off` is supported. Other map options are recorded as
unsupported textures. Missing libraries/materials produce diagnostics but retain
geometry; missing or undecodable images have explicit texture status values.
Files are limited to 512 MiB, material libraries to 16 MiB, and logical lines
to less than 1 MiB.

Run `smake TestOBJParser TestDAEParser`, then `./bin/TestOBJParser` and
`./bin/TestDAEParser` in the Linux debug build to test OBJ import and the
polygon triangulation shared with COLLADA.

## OpenSceneGraph binary models

AVIRead imports uncompressed little-endian version 80 `.osgb` files with Group,
PagedLOD and Geode nodes containing Geometry drawables. Triangle lists, strips and fans, indexed or
non-indexed, retain positions, winding and bottom-left UVs. One inline encoded
Texture2D image per drawable is decoded by the registered image parsers; missing
or failed decoders are recorded in the texture status. Shared StateSets reuse
the same decoded texture across drawables. Positions and UVs must
be float or double arrays with per-vertex binding. Normals, vertex colors and
material shading are not retained.

PagedLOD nodes must have one resident child. That child is imported as the
static model; external levels are not loaded and are reported in a diagnostic.
Nodes with no resident child or multiple resident alternatives, other scene
graphs, transforms, external textures, mirrored wrapping, additional texture
coordinate sets and unsupported serialization variants are rejected. Files are
limited to 512 MiB. Run `smake TestOSGBParser` and `./bin/TestOSGBParser` in
the Linux debug build for the parser regression test.

## Static raw IPv4 endpoint

In AVIRead, **Network > Virtual Network** opens a standalone window for
starting and stopping the static IPv4 endpoint. Select an active adapter,
generate or enter a virtual MAC, and enter an unused IPv4 address, subnet mask
and optional gateway. The adapter-derived MAC is stable for that adapter; use
the random option when several virtual networks share it. The window owns the
endpoint and stopping or closing it releases the raw socket. It does not change
the host's network configuration or make other AVIRead tools use the virtual
socket factory. DHCP is not yet available. The caller must ensure the virtual
IP and MAC do not conflict with other devices.

`Net::RAWSocketFactory` exposes the static IPv4 endpoint through the
`SocketFactory` UDP API. Construct it with a transport factory, interface
index, virtual MAC and MTU, check `IsError`, then call `SetStaticAddress`
before creating UDP sockets. It supports binding, connected and unconnected
UDP, receive timeouts and broadcast. Outbound sends wait up to three seconds
for ARP. Close sockets and stop their users before destroying the factory;
address configuration cannot change while sockets exist. Socket receive queues
hold up to 128 datagrams. Unsupported operations report an error through
`SocketGetLastError`; TCP, DHCP, IPv6, asynchronous receive, and multicast are
not implemented. `GetDefDNS` is not configured by this factory.

`Net::RAWIPv4Interface` provides a single-threaded, explicitly polled Ethernet
endpoint using a supplied socket factory, interface index, virtual MAC and MTU.
Configure its static address, netmask and optional gateway with
`SetStaticAddress`, then call `Poll` regularly. `SendUDP` returns `PendingARP`
without sending the datagram while resolving a next hop; continue polling and
retry. UDP delivery is through a callback. ARP and ICMP echo requests are
answered automatically. Check `GetInitStatus` and `GetLastError` for socket
creation and interface binding failures, including missing permissions.

The lower-level interface has no UDP socket/port management, DNS,
DHCP, TCP, IPv6, IP fragmentation or VLAN support, and does not detect IP
address conflicts. The caller must supply the actual interface MTU and avoid
concurrent or reentrant use. Linux raw Ethernet sockets require appropriate
privileges and a link that can transmit and receive the virtual MAC.

In the Linux debug build, run `smake TestRAWIPv4Stack RAWIPv4InterfaceTest RAWSocketFactoryTest`
and `./bin/TestRAWIPv4Stack`. To run the integration test in an isolated
network namespace (requires user namespaces and `iproute2`):

```
unshare -Urn sh -c 'ip link add rawtesta type veth peer name rawtestb &&
  ip link set rawtesta up && ip link set rawtestb up &&
  ./bin/RAWIPv4InterfaceTest && ./bin/RAWSocketFactoryTest'
```
