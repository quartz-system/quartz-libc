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
ABI and cross-release conformance tests belong in [quartz-contract](https://github.com/quartz-os-org/quartz-contract).
OS facilities such as service supervision sit behind quartz interfaces
implemented by [quartz-core](https://github.com/quartz-os-org/quartz-core).
The reference image assembles the tested component revisions.

Applications use the separate [libquartz](https://github.com/quartz-os-org/libquartz)
library for OS services such as service management and desktop notifications.

Status: design only. The exported ABI and implementation are pending.
