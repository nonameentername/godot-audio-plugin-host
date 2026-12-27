UNAME := $(shell uname)

ifeq ($(UNAME), Linux)
PLATFORM=linux
else ifeq ($(UNAME), Darwin)
PLATFORM=osx
else
PLATFORM=windows
endif

all: ubuntu mingw osxcross

cli:
	cmake -S . -B build/cli -DCMAKE_BUILD_TYPE=Debug -DAUDIO_PLUGIN_HOST_BUILD_TESTS=ON
	cmake --build build/cli -j

test-cli: cli
	./build/cli/bin/audio-plugin-host --backends-dir ./build/cli/backends --list
	./build/cli/bin/audio-plugin-host --backends-dir ./build/cli/backends --info --out build/cli/test_out.wav dummy://sine

dev-build:
	scons platform=$(PLATFORM) target=template_debug dev_build=yes debug_symbols=yes compiledb=true api_version=4.8

format:
	clang-format -i include/*.h core/*.cpp core/*.h core/cli/*.cpp tests/dummy_backend/*.cpp
	@if ls src/*.cpp src/*.h >/dev/null 2>&1; then clang-format -i src/*.cpp src/*.h; fi
	@if command -v gdformat >/dev/null 2>&1; then \
		files=$$(find . -name '*.gd' ! -path './godot-cpp/*' ! -path './modules/*'); \
		if [ -n "$$files" ]; then gdformat $$files; fi; \
	fi

SHELL_COMMAND = bash

docker-ubuntu:
	docker build -t godot-audiopluginhost-ubuntu ./platform/ubuntu

shell-ubuntu: docker-ubuntu
	docker run -it --rm -v ${CURDIR}:${CURDIR} -w ${CURDIR} godot-audiopluginhost-ubuntu ${SHELL_COMMAND}

ubuntu: ubuntu-debug ubuntu-release

ubuntu-debug:
	$(MAKE) shell-ubuntu SHELL_COMMAND='./platform/ubuntu/build_debug.sh'

ubuntu-release:
	$(MAKE) shell-ubuntu SHELL_COMMAND='./platform/ubuntu/build_release.sh'

docker-mingw:
	docker build -t godot-audiopluginhost-mingw ./platform/mingw

shell-mingw: docker-mingw
	docker run -it --rm -v ${CURDIR}:${CURDIR} -w ${CURDIR} godot-audiopluginhost-mingw ${SHELL_COMMAND}

mingw:
	$(MAKE) shell-mingw SHELL_COMMAND='./platform/mingw/build_debug.sh'
	$(MAKE) shell-mingw SHELL_COMMAND='./platform/mingw/build_release.sh'

docker-osxcross:
	docker build -t godot-audiopluginhost-osxcross ./platform/osxcross

shell-osxcross: docker-osxcross
	docker run -it --rm -v ${CURDIR}:${CURDIR} -w ${CURDIR} godot-audiopluginhost-osxcross ${SHELL_COMMAND}

osxcross:
	$(MAKE) shell-osxcross SHELL_COMMAND='./platform/osxcross/build_debug.sh'
	$(MAKE) shell-osxcross SHELL_COMMAND='./platform/osxcross/build_release.sh'

clean:
	rm -rf addons/audio-plugin-host/bin build

.PHONY: all cli test-cli dev-build format docker-ubuntu shell-ubuntu ubuntu ubuntu-debug ubuntu-release docker-mingw shell-mingw mingw docker-osxcross shell-osxcross osxcross clean
