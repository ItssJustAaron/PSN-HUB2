# PSN-HUB | BLACK FLAG RESYNCED — component notices and source

Interface and integration author: **ItssJustAaron**.

Experimental build for firmware 8.20 and the exact game ID/version listed. Local build, patch-engine and mock-backend checks passed. Other firmware is rejected by this build.

Target: native PS5 PPSA28183, game 01.006.038, firmware 8.20 with legacyJB.

[Download corresponding source](PSN-HUB-BlackFlag-Source.zip) · [GPL licence](COPYING) · [Component provenance](UPSTREAM.md) · [Additional notices](THIRD_PARTY_NOTICES.md) · [Patch provenance](PATCH-NOTICES.md).

Source archive SHA-256: `2d3d02a6c4c3f7d2d10ec6acad635f4b714c28ef745315771d3a0f5b582f404a`. ELF SHA-256: `1640f4aedfd50977c78fc95a466c1198abf238c3e4f6d6f035423002f8bed561`.

The source archive includes the exact menu core, native renderer/controller, pinned definitions, shsrv loader primitives, build scripts and host tests. It excludes compiled outputs. To reproduce, set PS5_PAYLOAD_SDK and LLVM_CONFIG and run `bash build.sh`; a PS5 payload SDK/LLVM installation is a separate build dependency. See the included README for preview/test instructions and limitations. Retained component copyright/licence notices identify upstream authors; PSN-HUB branding does not replace them.
