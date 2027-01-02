# NOVA FLUX v1.0.0

First stable release — Panasonic LUMIX GX9 (DC-GX9, firmware 1.5)

[简体中文](README_CN.md)

NOVA FLUX builds on NOVA GX9 and focuses on in-camera computational photography, exposure control and a streamlined shooting interface. It uses the existing compatible NOVA SD loader; this package does not install or modify camera Flash.

**Loader compatibility:** Compatible with the luxix and xwx memory injection methods; not compatible with QFPR's memory injection method.

## v.1.1 preview

The current release is [v1.0.0](https://github.com/stedio/nova-flux/releases/tag/v1.0.0). These screenshots come from the v.1.1 C menu simulator with a sample live view and exposure settings.

### Video bitrate

Under **Capture → Video**, set independent bitrates for 4K and FHD. Both settings are experimental. Actual bitrates vary by scene.

| 4K · 100 / 125 Mbps | FHD · 28 / 50 Mbps |
| --- | --- |
| ![4K set to 125 Mbps](images/v11-en-4K.png) | ![FHD set to 50 Mbps](images/v11-en-FHD.png) |

### Native grain and watermarks

Select **Edit Film → Texture → Grain Engine → Native**. When the watermark is the only additional effect, the camera applies it after native grain, avoiding a second grain pass. Burst shooting prioritizes native grain and may skip watermarks.

![Native grain selected in Edit Film](images/v11-en-native-grain.png)

**Single-shot fix** — NOVA FLUX checks the camera’s drive state alongside individual shutter presses. Holding the shutter briefly after a single shot no longer suppresses JPEG effects. Rapid single shots may still miss watermarks.

### Six watermark styles

Adjust text size, content, text color and logo color where supported. Center Overlay and Center Frame offer LUMIX or Panasonic logos, including Panasonic blue. Film Date retains its orange glow. The preview follows the camera’s aspect ratio. Framed styles crop part of the image.

| Film Date | Corner Mark |
| --- | --- |
| ![Orange date stamp](images/v11-en-retro-date.png) | ![Lower-right corner mark](images/v11-en-corner.png) |
| **Center Overlay · LUMIX** | **Center Frame · Panasonic** |
| ![White LUMIX logo](images/v11-en-center-overlay.png) | ![Panasonic blue logo](images/v11-en-center-white.png) |
| **Slim White** | **Dark Frame** |
| ![Slim White text colors](images/v11-en-white-frame.png) | ![Dark Frame text colors](images/v11-en-black-frame.png) |

## v1.0.0 highlights

### Multi-frame photography
- **Noise Reduction (NR):** multi-frame noise reduction for P/A/S/M (JPEG, electronic shutter).
- **Digital ND — Fixed:** multi-frame blending for a fixed camera without image registration.
- **Digital ND — Handheld:** motion-compensated blending, first-frame discard and adaptive frame selection to prioritize sharpness.
- **Digital ND — Background:** prioritizes stationary background texture and rejects misleading dominant motion, such as flowing water.
- NR and Fixed offer 2/4/6-frame selection; Handheld and Background offer 2/4/5 retained-frame targets and may retain fewer frames depending on alignment confidence. Longer effective integration is not equivalent to a physical ND filter.

Digital ND is intended for A mode, 4:3 L JPEG, electronic shutter. Moving subjects, parallax and large camera movement can still create artifacts.

**Film effect compatibility:** In multi-frame shooting (NR and all Digital ND modes), only the LUT is applied. Other film effects are disabled for the composite output.

### Exposure control
- Photo Auto ISO ceiling in 1/3 EV steps.
- Adaptive minimum shutter for P/A based on focal length and stabilization compensation. At the ISO ceiling, native exposure behavior still applies; this is not a hard shutter-speed limit.
- Automatic or manual stabilization compensation (0–4 EV) when adaptive minimum shutter is active.

### Film and color
- 50 selected built-in film looks across seven categories, with concise bilingual descriptions.
- Code-driven film canister icons: a shared compact graphic template, dynamic color palettes and film labels, with antialiased rendering. Reusing the template instead of separate full-size bitmap assets reduces UI resource storage and memory pressure.
- Film favorites and edit settings migration; existing custom LUT capacity retained.
- Live film color workflow and existing film editing controls.

### Dual grain engines
- **Native grain (default):** uses the camera's built-in grain engine instead of software JPEG post-processing, prioritizing faster rendering and compatibility with burst shooting and RAW+JPEG. Grain is applied to the JPEG output; RAW data remains untouched.
- **NOVA grain (xwx):** independently retains xwx's software grain engine and its fine/coarse grain and dynamic controls.
- **Automatic fallback:** with Native selected, enabling a watermark, vignette, HDF or Cool Edge automatically routes grain to the xwx software engine for the affected JPEG processing path. Native grain is not applied on top. The native grain strength is mapped to the matching fine-grain strength; Dynamic maps to fine-low with dynamic exposure/ISO scaling. When those effects are disabled, the native path resumes. The saved engine preference and grain settings are not overwritten.
- RAW-only capture and video do not receive native grain; software post-processing has its own capture constraints. No specific burst rate or rendering-speed improvement is guaranteed.

### Miscellaneous
- Refined bilingual menus, unified font weight, antialiased icons and switches, clearer selection and disabled states.
- Redesigned capture setting illustrations; compact Film Shelf layout with improved typography and description wrapping.
- Minimal HUD with NR/ND frame-count indicators and better spacing; stability HUD status visibility improved.
- Fixed menu-related inactivity behavior and the minimal HUD preventing normal camera suspension; retained FLUX suspend/resume and settings recovery.
- Fixed missing or clipped seconds in the recording timer; recording duration is displayed as MM:SS or H:MM:SS.
- Mechanical-shutter UI disables incompatible multi-frame options. Removed experimental Valley Shutter and unnecessary diagnostics.

## v1.0.0 known issue

- **Intermittent missing JPEG effects:** After changing an xwx post-processing setting (e.g. JPEG vignette), the first photo may occasionally be saved without the configured effects. Still under investigation.

## UI screenshots

Actual C/ARM-rendered UI from the verified v1.0.0 build (not design mockups). The HUD uses a simulated black live-view background. The SD capacity bar uses a synthetic 40 GiB free / 64 GiB total test fixture, not a physical card measurement.

| Main menu | Film Shelf |
| --- | --- |
| ![Main menu](images/home-en.png) | ![Film Shelf](images/shelf-en.png) |
| Adaptive minimum shutter | Handheld multi-frame |
| ![Adaptive minimum shutter](images/adaptive-en.png) | ![Handheld](images/handheld-en.png) |
| Background multi-frame | Gold personalization |
| ![Background](images/background-en.png) | ![Gold personalization](images/style-gold-en.png) |
| System — gold theme | System — teal theme |
| ![SD capacity, gold](images/system-en.png) | ![SD capacity, teal](images/system-en-teal.png) |
| Minimal HUD — ND5 | Minimal HUD — NR4 |
| ![ND5 HUD](images/hud-nd5.png) | ![NR4 HUD](images/hud-nr4.png) |

![Stability Meter](images/assist-en.png)

Edit Film → Texture → Grain Engine (switch between Native and NOVA).

![Grain Engine selection](images/grain-engine-en.png)

## Installation and rollback

Use only with an already installed, known-compatible NOVA GX9 SD loader and the supported firmware. Power off normally. Back up the existing three BIN files and configuration. Copy only GX9LDR.BIN, NOVAUI.BIN and NOVALUTS.BIN to the SD root. Do not copy test logs or other directories. If needed, power off and restore the backed-up files/configuration; do not flash firmware.

## Credits and licensing

NOVA FLUX is primarily based on **xwx-maker's NOVA GX9 v15.4.1**, which builds on the original NOVA project. Thank you to frxncyyy, xwx-maker, QFPR, hoangphi01, and all GX9 developers and testers for making this project possible.

Special thanks to QFPR for the additional AGPL-3.0 authorization covering his original Digital ND, motion compensation, background-priority and gyroscope stability HUD code.

NOVA FLUX's own contributions are designated **[AGPL-3.0](LICENSE)**. Third-party code, fonts, LUTs and other materials retain their own licenses. For a full list of contributors, sources, copyrights and license details, see [Third-party notices and credits](THIRD-PARTY-NOTICES.md) and [license scope](LICENSE-SCOPE.md).

## Validation

Based on field-tested RC2.4. The v1.0.0 Clean build passed all nine software verification gates and the user confirmed the physical test on 2026-12-31. Diagnostic-only code and SD diagnostic outputs were removed. The reserved RAM region and FLUX suspend/resume mechanism are preserved; 455,056 B used and 97,904 B free of the original 552,960 B reservation.
