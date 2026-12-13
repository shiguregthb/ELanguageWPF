# Ruffle runtime (bundled)

This directory contains the self-hosted Ruffle web runtime used by the optional
`WPF_Flash浏览器` component.

- Version: **0.8.0**
- Source: `https://unpkg.com/@ruffle-rs/ruffle@0.8.0/`
- Files:
  - `ruffle.js` (683,062 bytes)
  - `ruffle_web_bg.QDRSAAAZ.wasm` (14,638,326 bytes)
  - `LICENSE_MIT`, `LICENSE_APACHE`
- License: MIT OR Apache-2.0 (see the two license files)

The build script copies this directory next to `ELanguageWPF.Core.dll` as
`ruffle/`. The Flash browser resolves it from the Core.dll directory by default;
`Ruffle目录` can override the location.

Ruffle is not Adobe Flash. It is a compatible emulator; Stage3D, DRM and some
legacy sites are not supported. IE / Flash ActiveX mode exists as a fallback for
content that needs the original player, but requires a separately installed
(and EOL) Flash Player ActiveX.
