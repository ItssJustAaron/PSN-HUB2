# PSN-HUB | BO2 ZOMBIES

PSN-HUB edition by ItssJustAaron, based on TheRealRetro/BO2-PS5-Mod-Menu and DeadOps by ItsJokerZz. GPL-3.0-or-later; see COPYING and NOTICE.md. Compiler credits and original notices are retained.

## Required game and console setup

- Native PS5 Black Ops II Zombies: PPSA34502, contentVersion 01.010.000 only.
- Jailbroken PS5 with kstuff and an ELF loader on port 9021.
- This PSN-HUB build has not yet been tested on a console, including firmware 8.20 with legacyJB. It does not claim support for other game builds.

## Manager usage

Fully close Black Ops II and any other BO2 menu loader. In PSN-HUB Manager, open MOD MENUS -> PSN-HUB | BO2 ZOMBIES and press SEND. The single ELF carries the compiled script and prepares /data/PSN-HUB/BO2-Zombies/menu.gscbin automatically. It uses its embedded bytes at runtime. No Windows host, native installer app, separate script transfer or ps5debug helper is required by this payload.

Wait for the ready notification, then start BO2 and enter Zombies within five minutes. In a match, double-tap melee (R3 with the default layout) to open/close. D-pad Up/Down browses, Right selects, Left goes back. Use local/offline Zombies.

The payload logs to /data/PSN-HUB/BO2-Zombies/loader.log. Close and restart the game before switching menu builds. Game-specific weapon and round limitations from upstream still apply.

## Appearance and features

Purple panel and header, lime selected row, white normal text and dark selected text. Header: PSN-HUB | BO2 ZOMBIES. Welcome and footer: ItssJustAaron. Existing Self, Weapons, Zombies, Teleport and Game pages are retained. The menu is drawn with the game's HUD API.

## Rebuild

Install a C++20 host compiler and ps5-payload-sdk. Set PS5_PAYLOAD_SDK and, if needed, LLVM_CONFIG and LD_LIBRARY_PATH for the SDK's clang wrappers. HOST_CXX defaults to c++.

    ./build-psnhub.sh
    python3 tests/test_embedded_setup.py

The host T6 compiler builds installer/assets/_clientids.gsc into deadops-ps5/payload/psnhub-menu.gscbin. The payload embeds that bytecode and the original hook. No game executable or assets are included.

The setup tests check compiled-script magic, exact installed bytes, atomic replacement, cleanup on failure and directory symlink rejection. The script's external engine-call names match the upstream script fixture. The full check_gsc.py engine-table test needs your own decrypted codzm.elf and has not been rerun here. Upstream's exact-name/pass-through hook tests also pass locally. Actual gameplay remains unverified.

Upstream: https://github.com/TheRealRetro/BO2-PS5-Mod-Menu
Upstream revision: d41c0912cfac8244129766598913510c00df3657

## Corresponding source download

[Download the matching source archive](PSN-HUB-BO2-Zombies-Source.zip). [GPL licence text](COPYING). [Component notices](NOTICE.md).
