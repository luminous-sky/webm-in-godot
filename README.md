# webm-in-godot

> **NOTE:** The changes to the project to be reviewed for **week 9** are for the **standalone decoder**.\
> The most recent update to this project was adding audio support to the decoding process.\
> These changes were added to an SDL testing frontend for the standalone decoder but have **not been ported to the GDExtension** yet.

A program aiming to add additional webm video support to Godot to support more common video formats as Godot only currently supports the OGG Theora codec which some programs are unable to export to.

This is done through Godot's GDExtension system and the [godot-cpp](https://github.com/godotengine/godot-cpp/tree/godot-4.2.2-stable) bindings to provide an easier interface for the [libwebm](https://github.com/webmproject/libwebm), [libvpx](https://github.com/webmproject/libvpx), [vorbis](https://github.com/xiph/vorbis), and [opus](https://github.com/xiph/opus) libraries.

**NOTE:** This project is currently a work-in-progress with only basic playback features implemented while other features, like seeking, are not implemented.

![Godot Demo](./screenshots/godot_demo.png)
![SDL Decoder Demo](./screenshots/standalone_decoder_sdl.png)

![Decoder Output](./screenshots/output_demo.png)
![Video Demo](./screenshots/video_demo.png)

## Running

Releases of the program can be found at https://fractured-sky.itch.io/webm-in-godot.

### GDExtension builds

**NOTE:** The current minimum Godot version to run this extension is 4.4.

To run the GDExtension in Godot, copy the **entire** `bin` folder (**including** the `bin` folder itself) into the project's main folder so that it appears directly under `res://` in the FileSystem.

**Reload** the project or **reopen** Godot to ensure the GDExtension is fully initialized.

Then, import a WEBM file encoded using VP8 or VP9 into the FileSystem.

Create a Control node as the root node, then a VideoStreamPlayer under it. Expand both nodes by selecting each one, then clicking the anchor options button (green circle next to "View") and picking the full screen option (filled rectangle).

Drag the WEBM file into the player's "Stream" property and enable both "Autoplay" and "Expand".

Finally, run the created scene to see the video play in Godot.

### Standalone decoder

Currently, the standalone decoder comes in two formats:

- A desktop variant with an SDL front-end
- A console variant which can decode to a file

Currently, both variants must be ran from the **command line**.

The **desktop variant** supports two input formats:

- An input WEBM file (`./out video.webm`)
- An input WEBM file with an FPS counter (`./out video.webm show_fps`)

If `show_fps` is specified, then the current framerate of the decoded video is printed out to the console.

After running the program, the specified video will start decoding and playing in a new window. Once the video ends, the window will be closed automatically.

The **console variant** supports three input formats:

- An input WEBM file (`./out_cli video.webm`)
- An input WEBM file and an output video file (first 64 raw decoded images) (`./out_cli video.webm output_images`)
- An input WEBM file, an output video file (first 64 raw decoded images), and an output audio file (`./out_cli video.webm output_images output_audio`)

After the decoder finishes parsing all of the frames, basic information about the video file is outputted to the console.

If an output video file was specified, it can be converted back into a video using ffmpeg with the following command:

```sh
# RESOLUTION is the original video's resolution (such as 1920x1080)
# FRAMERATE is the original video's framerate (typically 30 or 60)
ffmpeg -f rawvideo -s RESOLUTION -pix_fmt yuv420p -framerate FRAMERATE -i output_images -c:v libvpx-vp9 -an out.webm
```

If an output audio file was specified, it can be converted back into an OGG file using ffmpeg with the following command:

```sh
# SAMPLE_RATE is the original video's sample rate (such as 44100 or 48000)
# CHANNELS is the original video's channel count (typically 1 or 2)
ffmpeg -f s16le -ar SAMPLE_RATE -ac CHANNELS -i output_audio out.ogg
```

The output video `out.webm` and output audio `out.ogg` can then be opened in a normal video/audio player.

## External dependencies

This program uses the `godot-cpp` GDExtension bindings which are licensed under the MIT License. The license can be found under the `godot-cpp` submodule or on the [project's repository](https://github.com/godotengine/godot-cpp/tree/godot-4.2.2-stable).

This program depends the following libraries:

- `libwebm` (BSD-3-Clause License) ([repository](https://github.com/webmproject/libwebm))
- `libvpx` (BSD-3-Clause License) ([repository](https://github.com/webmproject/libvpx))
- `vorbis` (BSD-3-Clause License) ([repository](https://github.com/xiph/vorbis))
- `opus` (Modified BSD-3-Clause License) ([repository](https://github.com/xiph/opus))

The desktop standalone decoder additionally depends on SDL3 (zlib license) ([repository](https://github.com/libsdl-org/SDL))

External libraries are not provided in this repository but should be installed on the system or placed under `thirdparty/include` (headers) and `thirdparty/lib` (shared libraries).

## Building

### Standalone program

CMake is used to build a standalone decoder program.

Assuming that the needed libraries have already been installed on the system or are placed under `thirdparty`, the following commands can be ran to compile the program.

```sh
mkdir build
cmake -B build
cmake --build build
```

### GDExtension

SCons is used to build the main GDExtension using godot-cpp.

First, make sure that the `godot-cpp` submodule has been initialized.

If it hasn't already been initialized, then run:

```sh
git submodule update --init
```

Then, run `scons` to compile the extension. Once compiling has finished, the extension should appear under the `project` folder.

Open the provided Godot project, import a WEBM file, and verify that the GDExtension loads and functions properly before using it in other projects.
