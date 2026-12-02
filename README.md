# SpongeOS

SpongeOS is an experimental hobby operating system. This repository contains the first bootable x86 prototype, its build system, the draft SpongeBob language specification, and the planned desktop/app structure.

## Current status

The current kernel is a small 32-bit x86 Multiboot prototype. It initializes VGA text output and a serial debug console, prints basic Multiboot memory information, and halts safely. It is not yet a graphical desktop and cannot run SpongeBob or SPA applications yet. C and Assembly are used for low-level bootstrap code while the native language/compiler is developed.

## Build

On Debian/Ubuntu install: `sudo apt install build-essential gcc-multilib grub-pc-bin grub-common xorriso mtools make qemu-system-x86`

Run `make`. The ISO is generated at `build/SpongeOS.iso`. Run `make check` to validate the Multiboot kernel and ISO, or `make run` to launch it in QEMU.

## ISO from GitHub

Every push to main triggers the Build SpongeOS ISO workflow. When it succeeds, open the repository Actions tab, select the latest successful Build SpongeOS ISO run, and download the `SpongeOS-ISO` artifact. Artifacts are retained for 30 days.

## Wallpaper

Add your image at `assets/wallpaper/Background.png`. The desktop is planned to use this path when the graphics/desktop milestone is implemented.

## Language

SpongeBob source files use `.spc` and the planned native application package uses `.spa`. See `SpongeBob/LANGUAGE.md`. The compiler/runtime are not implemented yet.

## Roadmap

- [x] Initial bootable kernel prototype
- [x] Automatic ISO build workflow with QEMU boot smoke test
- [x] Serial debug output and boot memory summary
- [ ] Interactive keyboard input and command shell
- [ ] Memory management
- [ ] Framebuffer graphics
- [ ] Translucent desktop, clock, wallpaper and dock
- [ ] SpongeBob lexer/parser/compiler
- [ ] Native SPA loader and built-in apps

Use a virtual machine for testing. SpongeOS is experimental and is not ready for daily use.
