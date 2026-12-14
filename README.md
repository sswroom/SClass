# SClass

Classes in C++(>=11) for building cross-platform applications.
See [SClassDemo](http://github.com/sswroom/SClassDemo) for sample usage

You need to generate ThirdParty files after getting file from git:
cd SClass
git submodule update --init
cd ThirdParty/miniz
mkdir _build
cd _build
cmake ..

For Windows version, please download [ffmpeg-master-latest-win64-gpl-shared.zip](https://github.com/BtbN/FFmpeg-Builds/releases/tag/latest) and extract to same directory as SClass.

It uses 'smake' as the build system. See [doc/smake.md](doc/smake.md) for
smake usage and configuration syntax. smake can be compiled as follows:

In linux (x64)
```
cd build/Linux_x64
make smake
```

In Windows (x64)
```
cd build/Windows_x64
mingw32-make smake
```

In FreeBSD (x64)
```
cd build/FreeBSD_x64
gmake smake
```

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


## Directory Description
### build
It is the directory for compiling to different. cc_xxxx means it is cross-compiled target, most likely it is compiling from Linux x64 platform.

### cppdoc
It is the directory of document generated using doxygen

### doc
It is the directory of document in md format for detailed description

### header
It is the directory for all header files.

### main
It is the directory for program entry.

### src
It is the directory for source files. (C/C++/Assembly)

### startup
It is the directory for startup file.

### ThirdParty
It is the directory for ThirdParty libraries source/header files.


## Naming Convention
### File Name
*_C.h - C-Styled function, all function should be named as *_xxx
*.hpp - template class with body