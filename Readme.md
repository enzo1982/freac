# ![fre:ac logo](https://freac.org/images/stories/freac_icon_smaller.png) fre:ac - free audio converter
[![Build Status](https://img.shields.io/github/actions/workflow/status/enzo1982/freac/continuous-build-linux.yml?branch=master)](https://github.com/enzo1982/freac/actions?query=branch%3Amaster) [![Last commit](https://img.shields.io/github/last-commit/enzo1982/freac.svg)](https://github.com/enzo1982/freac/commits/master) [![License](https://img.shields.io/github/license/enzo1982/freac.svg)](https://github.com/enzo1982/freac/blob/master/COPYING)

fre:ac is a free and open source audio converter. It supports audio CD ripping and tag editing and converts between various audio file formats.

![fre:ac on Ubuntu Linux](https://freac.org/images/freac-linux.png)

## Features
- Supported formats include MP3, MP4/AAC, Opus and FLAC
- Integrated CD ripper, player and tag editor
- Supports playlists, cue sheets and chapters
- Fast, multi-threaded conversion engine
- Ability to convert to multiple formats at once
- Can verify lossless input and output files
- Supports freedb/CDDB queries and submits
- Supports ripping of hidden tracks (HTOA)
- Supports fully automated CD ripping
- Support for using command line codecs
- User interface available in 40+ languages
- Optional command line interface

## Download
Pre-built packages for Windows, macOS, Linux and FreeBSD are available at [freac.org](https://freac.org/latest-release/).

## Installation
### Windows
fre:ac is distributed in two variants, an .exe file containing a setup wizard or alternatively a .zip archive that contains just the application without an installer. If you downloaded the .exe installer, simply run it and the setup wizard will guide you through the installation process creating start menu icons that will run fre:ac. If you downloaded the .zip package, please extract/move the contents to a location of your choice and run freac.exe to start fre:ac.

Alternatively, fre:ac may be installed from the Microsoft Store under this link: [fre:ac on the Microsoft Store](https://apps.microsoft.com/store/detail/freac-free-audio-converter/9P1XD8ZQJ7JD)

As another alternative, users of Windows package managers may install community-maintained packages of fre:ac using the following commands:

- [Chocolatey](https://chocolatey.org): `choco install freac`
- [Scoop](https://scoop.sh): `scoop install freac`
- [Winget](https://winget.run): `winget install {Package_ID}`. Example:
```
    » winget search "free audio" | findstr "fre:ac"
    fre:ac - free audio converter      9P1XD8ZQJ7JD   Unknown msstore
  
    » winget install 9P1XD8ZQJ7JD
```

### macOS
fre:ac is distributed as an Apple Disk Image (.dmg) file. To install it, open the .dmg image and drag the fre:ac application to a location of your choice like the desktop or the Applications folder. Then double click the application to start fre:ac.

Alternatively, users of the package manager [MacPorts](http://www.macports.org) may install fre:ac using the following command:

    sudo port install freac

### Linux
fre:ac is available as a Snap, Flatpak or AppImage package. The Snap and Flatpak versions can be found and installed from the respective app stores. Please note that these versions run in restriced environments and might offer limited functionality. The AppImage package must be marked as executable after downloading using the following command:

    chmod a+x freac*.AppImage
The AppImage can then be executed to start fre:ac.

### FreeBSD
fre:ac is available as a FreeBSD port and can be installed using the following command:

    sudo pkg install freac
Alternatively, there is a binary version of fre:ac distributed as a .tar.gz archive. Please extract the contents to a location of your choice and execute the freac binary to start fre:ac.

### Haiku
fre:ac is available as a HaikuPorts package and can be installed using the following command:

    pkgman install freac

## Compiling
fre:ac depends on the [BoCA audio component framework](https://github.com/enzo1982/boca/) and the [smooth Class Library](https://github.com/enzo1982/smooth/). Please build those first, following the instructions in their Readme files. All three are built using CMake 3.3 or later.

### Linux, *BSD, Solaris, Hurd, Haiku
Development packages for the following libraries need to be installed in order to build smooth, BoCA and fre:ac:

- For the smooth Class Library: libbz2, libcurl, libfribidi, libgtk+3.0, libjpeg, libxml2
- For the BoCA component framework: libcdio, libcdio-paranoia, libexpat, libpulse (Linux only), liburiparser
- For fre:ac itself: libudev (Linux only)

After installing smooth and BoCA, compile and install fre:ac with:

    mkdir build && cd build
    cmake -DCMAKE_BUILD_TYPE=Release ..
    make -j8
    sudo make install

Add `-DCMAKE_PREFIX_PATH=<prefix>` if smooth and BoCA are installed to a non-standard prefix. To uninstall, run `sudo make uninstall` in the build folder.

You should then be able to run fre:ac using `/usr/local/bin/freac` and the command line interface using `/usr/local/bin/freaccmd`.

### macOS
Use the same commands after installing smooth and BoCA. Building is supported on macOS 10.5.8 Leopard and later using the Xcode Command Line Tools and CMake. To create universal binaries, set `CMAKE_OSX_ARCHITECTURES` to the architectures smooth and BoCA were built for, e.g. `-DCMAKE_OSX_ARCHITECTURES="x86_64;arm64"`. The scripts in `packaging/macosx` create an application bundle from the installed files.

### Windows
Windows builds use smooth and BoCA from their build folders, which need to be for the same architecture. In a MinGW environment, run:

    mkdir build-x64 && cd build-x64
    cmake -DCMAKE_BUILD_TYPE=Release -Dsmooth_DIR=<smooth build folder> -DBoCA_DIR=<BoCA build folder> ..
    make -j8

This creates `bin` and `lib` folders in the build folder. `bin` contains the programs and `freac.dll` along with the translations, icons and manual, and the components in `bin/boca`. To run fre:ac from there, copy the BoCA DLL, the BoCA components and scripts to `bin/boca` and the smooth DLLs to `bin`.

To build using Visual Studio, use e.g.:

    mkdir build-vs-x64 && cd build-vs-x64
    cmake -G "Visual Studio 17 2022" -A x64 -Dsmooth_DIR=<smooth build folder> -DBoCA_DIR=<BoCA build folder> ..
    cmake --build . --config Release

The solution for use in the IDE is created in the build folder. Output is written to `[<platform>/]<configuration>`.

### Options
Pass these as `-D<option>=<value>` when configuring:

- `FREAC_UDEV`: watch for drive changes using libudev (Linux only, default `ON`)
- `FREAC_EXCEPTIONS`: keep C++ exceptions enabled (default `OFF`). RTTI is disabled if smooth was built without it.
- `FREAC_OUTPUT_DIR`: where to create the output folders

Optimized builds (`Release`, `RelWithDebInfo` and `MinSizeRel`) show the date of the build in the version string. Additional targets are `freac` (only the library) and `check` (build and run the tests).

----
The official fre:ac homepage: https://www.freac.org/

robert.kausch@freac.org,  
Robert Kausch
