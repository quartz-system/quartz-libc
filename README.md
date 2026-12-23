# mica

mica is the C library and runtime for native quartz applications.
Its ABI is part of the quartz compatibility contract. The goal is a
smaller supported surface than musl, with complete behavior for the
functions quartz publishes.

The first milestone covers process startup, allocation, byte strings,
numeric parsing, buffered I/O, and the thread facilities needed by the
first native test. That test will read a granted file, process it on a
worker thread, and write a formatted result. Keep the original executable
and rerun it after a base update.

This repository will own the implementation and headers. The published
ABI and cross-release conformance tests belong in [quartz-contract](https://github.com/quartz-system/quartz-contract).
OS facilities such as service supervision sit behind quartz interfaces
implemented by [quartz-core](https://github.com/quartz-system/quartz-core).
The reference image assembles the tested component revisions.

Applications use the separate [libquartz](https://github.com/quartz-system/libquartz)
library for OS services such as service management and desktop notifications.

## GNOME target

mica must run the source-built quartz GNOME reference stack on Linux
x86-64. Build GNOME and its dependencies against mica and test the
result as a full session. The acceptance run covers GDM login, GNOME
Shell startup, gem launch, logout and re-login, PipeWire playback,
and orderly shutdown. Existing glibc binaries are outside this target.

A baseline scan of seven current guest ELF objects (GNOME Shell, GJS,
GDM, GLib, GTK, PipeWire, and WirePlumber) found 308 distinct undefined
symbols with `GLIBC_*` versions. The sample spans threading, account
lookup, stdio, locales, character conversion, and math. It also includes
toolchain-specific imports and symbols from libraries such as libm.
Use the scan to locate consumers, then rebuild to determine what mica
must provide. Runtime-loaded modules and behavior exercised only at
runtime need separate checks.

## Implementation budget

The complete GNOME-capable Linux x86-64 runtime has a ceiling of
**30,000 production lines**. The 5,000-line target applies to the initial
static runtime and native application milestone.

Use the same counting method on both source trees. Count nonblank, non-comment lines in the implementation,
installed headers, architecture glue, and the runtime code required for
equivalent functions, including the dynamic loader and math. Count required
generated and vendored code. Exclude tests, documentation, and code for
other architectures from both totals. Publish the revision, file lists,
and counting method with the result.

Define required behavior through quartz-contract, native workloads,
and the GNOME reference build. Preserve readable code and complete
behavior for published functions, including errors and concurrency.
The GNOME lifecycle tests are the acceptance gate. The runtime must also fit the size ceiling to pass the milestone.

### Pinned musl baseline

musl 1.2.5 built for x86-64 with GCC 16.2.1 has **69,544 lines in
1,597 files** under this counting method. The 30,000-line ceiling is
about 57% smaller. The baseline covers the full musl x86-64 build, including
static and shared libc, startup objects, and installed headers. Sources
used by multiple objects count once.

The release archive `musl-1.2.5.tar.gz` has SHA-256
`a9a118bbe84d8764da0ea0d28b3ab3fae8477fc7e4085d90102b8596fc7c75e4`,
as pinned by Buildroot 2026.02. In a freshly extracted source tree, run
the following with `mica` set to the absolute path of this checkout.
The last command emits the counted file list and totals.

```sh
CC=gcc ./configure --target=x86_64-linux-musl --prefix=/usr
make -n AR=ar RANLIB=ranlib 'CFLAGS=-MD -MF $@.d' > commands.log
make -j8 AR=ar RANLIB=ranlib 'CFLAGS=-MD -MF $@.d'
make DESTDIR="$PWD/stage" install-headers > headers.log
python3 "$mica/tools/count-musl.py" . commands.log headers.log
```

## Static runtime prototype

On Linux x86-64, run `make check` with GCC and binutils. The build
produces `build/crt1.o` and `build/libc.a`. The smoke test links them
into a static executable with `-nostdlib -static -no-pie` and checks
argument and environment handling, returning from `main`, explicit
`_Exit`, and the byte-string functions.

Programs in this slice use the Linux initial process stack, `main`,
`environ`, and `_Exit`. The headers expose `memcpy`, `memmove`, `memset`,
`memcmp`, `strlen`, and `strcmp`. These interfaces are prototypes
pending publication in quartz-contract.

The allocator provides `malloc`, `calloc`, `realloc`, and `free`.
Allocations up to 1,024 bytes share 64 KiB mappings, using size classes
and recycling freed blocks. Large allocations keep their own mappings.
The allocator releases extra empty mappings and keeps at most one empty
mapping per size class for reuse.

Static startup initializes the initial thread's ELF TLS, and allocation
failures set `errno` to `ENOMEM`. The tests exercise initialized and
zero-filled TLS, allocation failure, block reuse, alignment, zeroing,
and preservation of the original allocation when `realloc` fails.

The static runtime also provides descriptor I/O and file status,
`strtol` and `strtoul`, basic file streams, and joinable threads with
independent TLS. The threaded fixture opens an input relative to a
directory descriptor, processes it on a worker, and flushes the formatted
result through stdout. It also exercises plain mutexes under contention.

`make install DESTDIR=/path/to/sysroot` installs the prototype headers,
`libc.a`, `crt1.o` for fixed-address static binaries, and `rcrt1.o` for
static PIE. Use `-nostdinc` with the installed and compiler-provided
headers, and `-nostdlib` when linking. Static PIE uses
`-static-pie -Wl,-z,nopack-relative-relocs` and handles relative RELA
relocations and RELRO without a dynamic interpreter.

Dynamic loading, the wider POSIX interface, and GNOME integration remain
open. The mica sysroot configured a static libffi 3.4.8 build. Compiling
libffi still requires mount-table support and additional stdio interfaces.
The quartz GNOME image continues to use glibc.

## License

mica is distributed under the [MIT License](LICENSE).
