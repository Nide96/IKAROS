# Linux x86-64 packages

## Starting IKAROS

The source script and newly built packages open the same French/English launcher by default. Use `--deck` to open it with the Steam Deck profile. Use `--opengl` to open the classic OpenGL menu directly. A flight argument such as `--paris 2 100 12` still starts OpenGL immediately. Use `--vulkan --medium --paris 12` for direct Vulkan flight.

For a source checkout, run `./packaging/linux/raccourci.sh` once to add IKAROS to your own applications menu. The shortcut launches the checkout’s `jouer.sh`. Rerun the script after moving the checkout, or run `./packaging/linux/raccourci.sh --remove` to remove that entry. It uses a different desktop ID from Flatpak.

## Building

Use a clean checkout in Debian 12 for the AppImage. Install the packages listed in [bookworm.txt](bookworm.txt) in the build environment. The build downloads and checks pinned SDL3, curl, appimagetool and Type 2 runtime archives. The sources and build tools remain in the working directory. Rebuild in a fresh directory to avoid mixing old map or library files.

```sh
packaging/linux/build.sh build/linux
dist/*.AppImage --appimage-extract-and-run --smoke
dist/*.AppImage --appimage-extract-and-run --deck --check-maps
```

The AppImage bundles the launcher, map previews, game binaries, map data, fonts, notices and libraries. Debian builds enable SDL GPU and use `glslc` to compile the Vulkan shaders into `gpu/` beside `ikaros_gpu`. OpenGL-only builds can omit the Vulkan executable and shaders. Both renderers use the system graphics stack. The baseline is glibc 2.36 and GLIBCXX_3.4.30. The AppImage runtime needs FUSE for normal mounting. The extraction option also works on systems where mounting is unavailable.

The build checks the distributed map data, drone mesh and launcher images against [SHA256SUMS](SHA256SUMS). Update this manifest when those assets change. Versioned checksums in the documentation describe earlier releases.

On a host with Flatpak 1.16+ and Flathub, use the same tested game files to build a single-file bundle. The packaging tools need no SDK installation. Run these commands from the same checkout.

```sh
dist/*.AppImage --appimage-extract >/dev/null
packaging/linux/package.sh squashfs-root . dist flatpak
(cd dist && sha256sum *.AppImage *.flatpak > SHA256SUMS)
flatpak install --user -y --bundle dist/*.flatpak
flatpak run io.github.Nide96.IKAROS --smoke
flatpak run io.github.Nide96.IKAROS --deck --check-maps
```

The Flatpak requests GPU, input devices, audio, Wayland and fallback X11 access. It does not request host files or network access. The optional HTTP instructor is unavailable there. Use the source scripts for FFmpeg exports.

## Graphics checks

Run the executable with `--diagnostic` from the target desktop to check OpenGL. Software rendering selects Eco. An unknown GPU starts on Balanced. On a Steam Deck, the first launch enables fullscreen and adaptive scaling with a 1280 × 800 target. The lower bound is 50% per axis. The UI keeps its native resolution. Use `--deck --paris 1 85` to force Deck controls and override the initial preset. An explicit quality selection takes priority.

The test suite checks the preset policy and SDL virtual controller events. The map check renders the menu, Val d’Or, Perth and Paris at 1280 × 800 through EGL. A software render does not measure hardware frame rates. Still check a physical controller, fullscreen, sleep and resume, and frame times on a real Steam Deck.

## Releases

The Linux workflow builds and tests the AppImage on Debian 12, runs it on Debian 13, Ubuntu 24.04 and Fedora 43, checks SDL window creation with Xvfb and headless Weston, and tests the Flatpak separately. A manual workflow run on the upstream main branch or a main commit with `[linux-rc]` in its message can publish a pre-release after all jobs pass. The release step leaves existing releases untouched.
