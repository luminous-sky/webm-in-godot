# Third-party dependencies

This repository does not provide all of the external dependencies needed to build and run the program.

Instead, the required libraries are expected to be either installed on the system or placed under `include` (headers) and `lib` (shared libraries) in this folder.

Currently, the following libraries are required for the main decoder:

- libwebm ([repo](https://github.com/webmproject/libwebm)) (BSD-3-Clause)
- libvpx ([repo](https://github.com/webmproject/libvpx)) (BSD-3-Clause)
- vorbis ([repo](https://github.com/xiph/vorbis)) (BSD-3-Clause)
- opus ([repo](https://github.com/xiph/opus)) (Modified BSD-3-Clause License)

Additionally, for the standalone program, the following libraries are also required:

- SDL3 ([repo](https://github.com/libsdl-org/SDL)) (zlib)
