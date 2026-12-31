# v1.0.0 publication status

Private review only. No public redistribution clearance is asserted. Original FLUX contributions use AGPL-3.0; third-party terms remain in LICENSES, THIRD-PARTY-NOTICES.md and LICENSE-SCOPE.md.

The checked-in source corresponds to the final v1.0.0 Clean label build. All nine software verification gates passed, including linked bilingual UI, native processing and FLUX suspend/resume. RC2.4 and the previous Clean binary were field-tested; the final label-only binary has not been separately field-tested. Source hashes are in SOURCE-SHA256.json. The full corresponding-source and resource-generation chain and remaining third-party permissions must be confirmed before public redistribution.

Build environment: Linux/WSL, ARM GNU GCC 14.2.1, Python 3; provide the toolchain separately under source/toolchain/arm-gnu-toolchain-*/bin. From source, run GX9_EXPERIMENT=1 sh build.sh. The toolchain is not bundled. Asset-generation-evidence is historical build evidence, not a claim of complete reproducibility.

The current review repository and its historical commits must remain private. Prepare a separate clean publication repository only after release clearance.
