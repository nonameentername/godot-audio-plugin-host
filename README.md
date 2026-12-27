godot-audio-plugin-host
=======================

[![builds](https://github.com/nonameentername/godot-audio-plugin-host/actions/workflows/builds.yml/badge.svg)](https://github.com/nonameentername/godot-audio-plugin-host/actions/workflows/builds.yml)
[![docker_builds](https://github.com/nonameentername/godot-audio-plugin-host/actions/workflows/build_images.yml/badge.svg)](https://github.com/nonameentername/godot-audio-plugin-host/actions/workflows/build_images.yml)

Godot GDExtension library and standalone CLI for hosting audio plugins (LV2, VST3, CLAP, AU) through a unified, dynamically loaded C ABI backend architecture. Currently targets Godot v4.8 stable release.

Backends using godot-audio-plugin-host
--------------------------------------

* [godot-lv2-host](https://github.com/nonameentername/godot-lv2-host) - LV2 audio plugin backend.
* [godot-vst3-host](https://github.com/nonameentername/godot-vst3-host) - VST3 audio plugin backend.
* [godot-clap-host](https://github.com/nonameentername/godot-clap-host) - CLAP audio plugin backend.
* [godot-au-host](https://github.com/nonameentername/godot-au-host) - AU audio plugin backend.


How to Install
--------------

Download the latest [release](https://github.com/nonameentername/godot-audio-plugin-host/releases/latest) (or install via `godot-package`) together with the format backend(s) you need and extract into your Godot project.

```gdscript
extends "res://addons/godot-package/package.gd"

func _requirements():
	dependency("nonameentername/godot-audio-plugin-host", {"tag": "v0.1.0"})
	dependency("nonameentername/godot-lv2-host", {"tag": "v0.2.0"})
```

How to Build
------------

### Standalone CLI & Core Library (CMake)

```bash
make cli
make test-cli
```

### All Platforms (Docker)

This project uses Docker to build for different platforms.
The build scripts were developed using Ubuntu (x86_64).

1. Install Docker using apt:

```bash
sudo apt install docker.io
```

2. Add user to docker group:

```bash
sudo usermod -a -G docker $USER
```

3. Initialize git submodules:

```bash
git submodule update --init --recursive
```

4. Build project using make:

```bash
# build all platforms
make all

# build for ubuntu
make ubuntu

# build for windows
make mingw

# build for macOS
make osxcross
```
