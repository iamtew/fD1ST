<img src="assets/logo.png" alt="fD1ST" width="160">

# fD1ST

**fD1ST** is DIST, a stereo distortion / saturation effect. Spoken name DIST. The leading *f* is fx. Never “fist.” Tagline: **Watch the signal break.**

Rewrite in progress. Forest Depth chrome. Three-band Glow saturator with a log spectrum. Work in progress for the catalog.

`just build-debug` builds Debug and copies `fD1ST.vst3` into `Common Files\VST3` (close the DAW first; UAC). `just self-test` runs the standalone with `--self-test` and does not copy.

VST3. Stupid Audio. [MIT](LICENSE). Site: [docs/](docs/index.html). Manual: [docs/docs.html](docs/docs.html).

The site backdrop is `docs/fx.js`, a PixiJS scene kept in sync with the other Stupid Audio sites. Add `?fx` to any page to preview it full screen with the page chrome hidden; `?fx=false` keeps the normal page.

## Release

Windows, Linux, and macOS files come from GitHub Actions (`.github/workflows/dist.yml`). Run it from the Actions tab for artifacts only, or push a numeric tag such as `0.0.1` (no `v` prefix) to build and publish a GitHub Release with the files attached. `<version>` is the `version` in `fD1ST.jucer`.

The `dist` artifact holds:

- `fD1ST-<version>-win-x64-vst3.zip`
- `fD1ST-<version>-win-x64-installer.msi`
- `fD1ST-<version>-linux-x64-vst3.zip`
- `fD1ST-<version>-mac-universal-vst3.zip`

The MSI installs the VST3 into `Common Files\VST3` by default; the folder can be changed.

The Mac zip is ad-hoc signed, not notarized. Gatekeeper blocks it until you right-click Open, or run `xattr -dr com.apple.quarantine` on the `.vst3`. The Linux build uses the system ALSA, FreeType, fontconfig, and X11 libraries.

`just build-dist` on Windows writes the VST3 zip and the MSI. Building the MSI needs the .NET 8 SDK.
