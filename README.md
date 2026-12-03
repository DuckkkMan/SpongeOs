# SpongeOS

SpongeOS is an experimental hobby operating system. This repository contains an early 32-bit x86 kernel, a first graphical desktop preview, the ISO build pipeline, and the draft SpongeBob language design.

## Current status

The current kernel requests a 1024x768x32 Multiboot framebuffer from GRUB and draws a first desktop mockup directly into that framebuffer. It includes a menu bar, a welcome window, a dock, and a pointer graphic. It does not yet have a working mouse, keyboard input, movable windows, application processes, audio, networking, or the SpongeBob compiler. Those require further kernel drivers and subsystems. C and Assembly remain the low-level bootstrap while the native SpongeBob language is developed.

The desktop currently uses a built-in dark gradient, so no wallpaper file is required.

## Build

On Debian/Ubuntu install:

`sudo apt install build-essential gcc-multilib grub-pc-bin grub-efi-amd64-bin grub-common xorriso mtools make qemu-system-x86`

Run `make`. The ISO is generated at `build/SpongeOS.iso`. With both GRUB BIOS and EFI packages installed, `grub-mkrescue` creates a hybrid ISO with BIOS and x86_64 UEFI boot entries. Run `make check` to validate the Multiboot kernel and ISO, or `make run` to launch it in QEMU (BIOS mode).

## ISO from GitHub

Every push to `main` runs **Download SpongeOS ISO**. When the workflow succeeds, open the repository Actions tab, select the successful run, and download the `SpongeOS-Hybrid-ISO-BIOS-UEFI` artifact. It contains one ISO that can boot in Legacy BIOS or x86_64 UEFI mode, plus its SHA-256 checksum. Artifacts are retained for 30 days. The workflow tests both boot paths in QEMU before publishing the artifact.

## Language

SpongeBob source files use `.spc` and the planned native application package uses `.spa`. See `SpongeBob/LANGUAGE.md`. The compiler/runtime are not implemented yet.

## Roadmap

- [x] Initial bootable kernel prototype
- [x] Automatic ISO build workflow
- [x] Serial debug output
- [x] First framebuffer desktop preview (menu bar, welcome window, dock)
- [ ] Keyboard and mouse drivers
- [ ] Window manager and interactive app launcher
- [ ] Memory management and task scheduling
- [ ] SpongeBob lexer/parser/compiler
- [ ] Native SPA loader and built-in apps

Use a virtual machine for testing. SpongeOS is experimental and is not ready for daily use.
