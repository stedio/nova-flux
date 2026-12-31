# NOVA FLUX — Third-party notices and credits

## License scope

NOVA FLUX's own original contributions are designated GNU Affero General Public License, version 3 (AGPL-3.0). The main development base, NOVA GX9 by xwx-maker, declares AGPL-3.0. The full AGPL text is in LICENSE. This does not relicense third-party work or override any original notice or restriction. The combined distribution must comply with all applicable licenses; outstanding clearance is documented in the private release review. This is a review-stage notice, not permission to publish the current combined artifacts.

## Code lineage and research

- **xwx-maker and NOVA GX9 contributors** — the primary foundation, v15.4.1 (GX9 branch), camera runtime, menu and film workflow. https://github.com/xwx-maker/nova-gx9/tree/nova-gx9 — AGPL-3.0, with upstream and third-party terms preserved.
- **frxncyyy and the NOVA contributors** — original GX80/GX85 NOVA, in-camera film simulation, 9×9×9 hardware 3D LUT and cube architecture. Copyright (c) 2026 frxncyyy and the NOVA contributors. https://github.com/frxncyyy/nova — original archived MIT + Commons Clause text retained; historical grant scope not yet resolved.
- **QFPR and gx9-nova contributors** — Digital ND, motion-vector correction, background-priority and gyroscope stability research. Copyright (c) 2026 gx9-nova Contributors; original upstream notice retained. https://github.com/qfpr/gx9-nova — QFPR explicitly granted additional AGPL-3.0 permission to use, modify and redistribute his independently authored Digital ND (including motion correction/background priority) and gyroscope stability HUD code in NOVA FLUX. The original repository and other modules retain their original terms. A copyright-interest claim is not made over stock camera interfaces; the remaining wrapper-code provenance is still under review.
- **hoangphi01 / NOVAX9 / LUXIX** — GX9 SD loader, community camera research, and GPL-3.0-or-later fontpack adaptation identified in nova_rle.h. https://github.com/hoangphi01/Luxix — own code GPLv3; other materials have separate terms. No proprietary loader-installation images or original branding distributed here.
- Community research credited by the upstream projects: **flickering-star** (https://github.com/flickering-star/lumix-firmware-research), **Muyky**, **FuchaZ**, **iampaulc** (https://github.com/iampaulc/open-camera-firmware), **angelevil-code**, and all other GX9 researchers, testers and contributors. Acknowledgment does not assert that every project is directly linked in this build.
- **HNGSeries / M-Film** (https://github.com/HNGSeries/mfilm-canon-film-simulation) and **caduceus-ep7** — upstream look/film catalog research and recipes referenced in NOVA generation documentation; retain applicable licenses where expressions or data are actually inherited. Final retained-code/asset scope under review.

## LUT data (separate licenses; not covered by the project AGPL)

- **Yahia / Film-Luts** — Copyright (c) 2024 Yahia, MIT for the collection/packaging where applicable; https://github.com/YahiaAngelo/Film-Luts. Original LUT authors retain their rights; the maintainer does not claim ownership of the underlying tables.
- **Pat David, RawTherapee and G'MIC film simulation contributors** — HaldCLUT lineage where applicable, CC BY-SA 4.0 (https://creativecommons.org/licenses/by-sa/4.0/); modifications include conversion to 9×9×9 camera tables and selection/repacking.
- **Stuart Sowerby** (https://blog.sowerby.me/fuji-film-simulation-profiles/) and other original LUT creators, including the print-film LUT lineage referenced upstream; individual origin/license must still be confirmed. Credit does not imply a permission grant.
- **João Almeida / t3mujinpack** — Copyright (c) 2017 João Almeida; MIT; https://github.com/t3mujinpack/t3mujinpack. Selected records: Kodak Gold 200, CineStill 800T, CineStill 50D, converted from the original styles.
- **Panasonic** — V-Log to 709 official LUT source; https://av.jpn.support.panasonic.com/support/global/cs/dsc/download/lut/index.html. Redistribution permission not established. Official camera trademarks and third-party film/brand names identify the compatible device or look approximations, not an endorsement.

## Fonts — SIL Open Font License 1.1

- Barlow Condensed — Copyright 2017 The Barlow Project Authors, https://github.com/jpt/barlow.
- Noto Sans SC — Copyright 2014–2021 Adobe, with Reserved Font Name 'Source', from the archived OFL notice.
- Inter — Copyright 2020 The Inter Project Authors, https://github.com/rsms/inter.
- Manrope — Copyright 2018 The Manrope Project Authors, https://github.com/sharanda/manrope.

Original license texts are retained in LICENSES. Other inherited image/graphic assets require provenance verification. No ownership claim is made over any third-party contribution.

Thank you to every developer, reverse engineer, font designer, LUT author and GX9 community member who shared their work and tested the project.
