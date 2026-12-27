# PSN-HUB | HOGWARTS LEGACY — component notices and source

Interface and integration author: **ItssJustAaron**.

Experimental build for firmware 8.20 and the exact game ID/version listed. Local build, patch-engine and mock-backend checks passed. Other firmware is rejected by this build.

Target: native PS5 PPSA01593, game 01.000.013, firmware 8.20 with legacyJB.

[Download corresponding source](PSN-HUB-Hogwarts-Source.zip) · [GPL licence](COPYING) · [Component provenance](UPSTREAM.md) · [Additional notices](THIRD_PARTY_NOTICES.md) · [Patch provenance](PATCH-NOTICES.md).

Source archive SHA-256: `0fa92f484129bec30bef97516656da2376abe88e0e6b2fce6713c52aaf169035`. ELF SHA-256: `897dc8a382fd457ac668aaa02a989ccfb6d673abf08821cfa6a33b452b2d9ab9`.

The source archive includes the exact menu core, native renderer/controller, pinned definitions, shsrv loader primitives, build scripts and host tests. It excludes compiled outputs. To reproduce, set PS5_PAYLOAD_SDK and LLVM_CONFIG and run `bash build.sh`; a PS5 payload SDK/LLVM installation is a separate build dependency. See the included README for preview/test instructions and limitations. Retained component copyright/licence notices identify upstream authors; PSN-HUB branding does not replace them.
