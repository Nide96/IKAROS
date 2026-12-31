# Linux x86-64 packages

## Starting IKAROS

The source script and newly built packages open the same French/English launcher by default. Use `--deck` to open it with the Steam Deck profile. Use `--opengl` to open the classic OpenGL menu directly. A flight argument such as `--paris 2 100 12` still starts OpenGL immediately. Use `--vulkan --medium --paris 12` for direct Vulkan flight.

For a source checkout, run `./packaging/linux/raccourci.sh` once to add IKAROS to your own applications menu. The shortcut launches the checkout’s `jouer.sh`. Rerun the script after moving the checkout, or run `./packaging/linux/raccourci.sh --remove` to remove that entry. It uses a different desktop ID from Flatpak.

## DJI radio support

A source build or AppImage accepts `--rc-n3`, `--rc-n1`, `--rc-n2` or `--dji` as its first argument. The launcher can also enable the bridge in **Radio → USB diagnostics**. Both methods opt in for this session. The [radio guide](../../docs/after-050/README.en.md#flying-with-a-dji-controller-on-linux) lists the hardware actually tested.

The launcher resolves its optional USB helper relative to the installed binary. The host needs Python 3, Polkit and udev for assisted rule installation. Flatpak retains its existing device permissions. It can use SDL input devices but does not grant access to RC-N serial ports by default. Package startup checks do not exercise physical radio hardware.

## Local lighting

The Vulkan package includes 25 precomputed light volumes beside the shaders. Paris uses 23 volumes covering Rivoli, Les Halles, the Marais, the Louvre and the [covered passages](../../docs/v86/README.md). Perth loads Elizabeth Quay and Val d’Or loads the east chalet. If a file is missing, damaged or out of date, the renderer uses the map’s general lighting in that area. Embree 4 is only needed to [regenerate the volumes](../../docs/v67/cuisson.md). Include the new files and their checksums in the package after changing the baked geometry.

## Building

Use a clean checkout in Debian 12 for the AppImage. Install the packages listed in [bookworm.txt](bookworm.txt) in the build environment. The build downloads and checks pinned SDL3, curl, appimagetool and Type 2 runtime archives. The sources and build tools remain in the working directory. Rebuild in a fresh directory to avoid mixing old map or library files.

```sh
packaging/linux/build.sh build/linux
dist/*.AppImage --appimage-extract-and-run --smoke
dist/*.AppImage --appimage-extract-and-run --deck --check-maps
```

The AppImage bundles the launcher, map previews, game binaries, map data, fonts, notices and libraries. Debian builds enable SDL GPU and use `glslc` to compile the Vulkan shaders into `gpu/` beside `ikaros_gpu`. OpenGL-only builds can omit the Vulkan executable and shaders. Both renderers use the system graphics stack. The baseline is glibc 2.36 and GLIBCXX_3.4.30. The AppImage runtime needs FUSE for normal mounting. The extraction option also works on systems where mounting is unavailable.

The build checks the distributed map data, light volumes, drone mesh, launcher previews, photo sheets and opening film against [SHA256SUMS](SHA256SUMS). CI checks the installed copies in the AppDir against the same manifest. Update it when those assets change. Versioned checksums in the documentation describe earlier releases.

The packages ship precompiled shaders and open the menu directly. On the home screen, press **F7** or **L1 / LB** to watch the 720p opening film. Debian 12 supplies the development files for dav1d and Vorbis. The AppImage and Flatpak include the matching runtime libraries, Ogg and their license notices. The build replays the film using the staged assets with SDL dummy drivers and checks which shared libraries actually loaded.

On a host with Flatpak 1.16+ and Flathub, use the same tested game files to build a single-file bundle. The packaging tools need no SDK installation. Run these commands from the same checkout.

```sh
dist/*.AppImage --appimage-extract >/dev/null
packaging/linux/package.sh squashfs-root . dist flatpak
(cd dist && sha256sum *.AppImage *.flatpak > SHA256SUMS)
flatpak install --user -y --bundle dist/*.flatpak
flatpak run --user io.github.Nide96.IKAROS --smoke
flatpak run --user io.github.Nide96.IKAROS --deck --check-maps
```

The Flatpak requests GPU, input devices, audio, Wayland and fallback X11 access. It does not request host files or network access. The optional HTTP instructor is unavailable there. Use the source scripts for FFmpeg exports.

### Flatpak branches and shared profile

The packager reads [VERSION](VERSION). Versions matching `X.Y.Z-rc.N`, such as `0.70.0-rc.1`, use the `rc` branch. All other versions keep the `stable` branch. Both can be installed together. A newer candidate updates the `rc` branch and leaves the stable build installed.

Flatpak makes the last branch installed current. The desktop shortcut and the checks above use that branch. To select a branch for one launch, use the matching command.

| Branch | Command |
| --- | --- |
| Release candidate | `flatpak run --user --branch=rc io.github.Nide96.IKAROS` |
| Stable | `flatpak run --user --branch=stable io.github.Nide96.IKAROS` |

If both are installed, `flatpak make-current --user io.github.Nide96.IKAROS stable` restores the stable shortcut. Replace `stable` with `rc` to switch back.

**Both branches share your pilot profile.** They use the same application ID and store settings, records, captures and flight logs under `~/.var/app/io.github.Nide96.IKAROS/data/ikaros/`. Switching branches keeps any changes made to that data.

## Graphics checks

Run the executable with `--diagnostic` from the target desktop to check OpenGL. Software rendering selects Eco. An unknown GPU starts on Balanced. On a Steam Deck, the first launch enables fullscreen and adaptive scaling with a 1280 × 800 target. The lower bound is 50% per axis. The UI keeps its native resolution. Use `--deck --paris 1 85` to force Deck controls and override the initial preset. An explicit quality selection takes priority.

The test suite checks the preset policy and SDL virtual controller events. The map check renders the menu, Val d’Or, Perth and Paris at 1280 × 800 through EGL. A software render does not measure hardware frame rates. Still check a physical controller, fullscreen, sleep and resume, and frame times on a real Steam Deck.

## Releases

The [Linux workflow](../../.github/workflows/linux.yml) builds and tests the AppImage on Debian 12, runs it on Debian 13, Ubuntu 24.04 and Fedora 43, checks SDL window creation with Xvfb and headless Weston, and tests the Flatpak separately.

Publishing requires all four groups of checks to pass on `Nide96/IKAROS`, branch `main`. Only the repository owner can initiate or rerun a publishing workflow. A pull request never publishes packages.

| [VERSION](VERSION) | Request | Result |
| --- | --- | --- |
| `X.Y.Z` | Push directly to `main` with the tip commit subject starting with `[linux-release]` followed by a space and the title | Stable release marked as latest |
| `X.Y.Z-rc.N` | Push to `main` with `[linux-rc]` in the tip commit message, or start the workflow manually on `main` | Pre-release |
| Development or stable version | Start the workflow manually, or push without a marker | Build and test only |

Use a single lowercase marker and a matching package version. Mixed or repeated markers block publication. The two artifacts must be named `IKAROS-<version>-x86_64.AppImage` and `IKAROS-<version>-x86_64.flatpak`. The workflow creates a fresh `SHA256SUMS` for the release files, tags the tested commit as `v<version>` and uploads the verified files together.

For 0.30.0 the release also includes *Paris at three speeds* in 1080p60 and 720p30. The job checks both files against the [film manifest](../../docs/media/paris-030/release.json) before creating the tag. The fragment identifiers in the manifest are for the initial transfer only. For long-term access, download the complete MP4 files from [the release](https://github.com/Nide96/IKAROS/releases/tag/v0.30.0). The source checkout includes the 20-second preview and the stills.

Existing tags and releases are never replaced. If a run stops after creating the tag, inspect the tag and any draft release before continuing. Rerunning the workflow cannot overwrite them. For a full verification, download all assets into one directory and run `sha256sum --check SHA256SUMS` there. For a single package, download it alongside `SHA256SUMS` and run `sha256sum --check --ignore-missing SHA256SUMS`. Check that the selected filename appears in the output with a successful result.

## Passport compatibility

Run `packaging/linux/legacy-profile.sh /path/to/0.54.0 build/passport-054`
with the build dependencies available. This uses the original 0.54.0
passport test to generate 19 personal bests and placeholder photos in a
new directory. No player data is used. CI pins the original test sources.

Run `packaging/linux/check-passport.sh squashfs-root/AppRun build/passport-054`
or `packaging/linux/check-passport.sh --flatpak build/passport-054` after
installing the bundle for the current user. Each check opens a new profile
and a 71-objective passport twice. The original times, medals, ghost lengths
and file contents must remain unchanged. In 0.70.0-rc.1 the original profile
shows 71 of 74 goals. Both Tuileries courses must be
available with empty scores. The Flatpak test uses a temporary directory
inside its normal data location.
