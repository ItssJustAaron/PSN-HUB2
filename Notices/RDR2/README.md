# PSN-HUB | RDR2 — experimental PS5 back-compat port

Custom appearance and integration by ItssJustAaron. This is a new port of the editable cowboy-menu base; it does not embed ACE-HIGH.

## Exact target and usage

EU Red Dead Redemption 2 PS4 CUSA08519, APP_VER 01.32 (game 1.32), running in PS5 backward compatibility. Other IDs and versions are rejected by the plugin. A compatible jailbreak, kstuff and ELF loader on 9021 are needed. A separate HEN stack and ps5debug server are not used by this loader.

Close RDR2 and other RDR2 plugin loaders first. SEND the single ELF from Manager, wait for the ready notification, then start RDR2 within five minutes and enter Story Mode. The loader waits 30 seconds after detecting the executable before trying the plugin. Open/close with R1 + Circle. D-pad navigates/adjusts, Cross selects, Circle goes back.

The ELF installs /data/PSN-HUB/RDR2/PSN-HUB-RDR2.prx and loader.toml automatically. Settings use settings.ini. Diagnostics use loader.log and menu.log in the same directory. Directory permissions are adjusted only within this menu's folder. No global ploader configuration is edited.

## Appearance and feature scope

Purple panel, lime selection, regular light text and dark selected text; PSN-HUB | RDR2 header and By ItssJustAaron footer. Player, Weapon Options, Horse Options, Money, Weather & Time and Settings pages come from the editable base. The native handler offsets and feature code are unchanged. This build has no external image/mascot dependency.

## Validation and limits

Local tests pass for UI selectors and branding, configuration round trips, protection lifecycle, honor calculations, exact SFO ID/version matching and malformed input rejection, unsupported hook instruction rejection, exact embedded-plugin installation, private EU-only loader configuration, atomic file replacement and failure cleanup. The plugin imports ordinary game/libkernel APIs rather than GoldHEN-only process-info syscalls.

NO CONSOLE TEST HAS BEEN COMPLETED for this port, including PS5 8.20 + legacyJB. If executable discovery or the guarded prologue check fails, the plugin does not install its hook. Feature/offset compatibility beyond the source's declared build has not been established. Restart the game before switching builds. This is an experimental release, not a confirmed working PS5 menu.

## Rebuild

Use OpenOrbis toolchain release 0.0.1.560-66f503f, LLVM 19.1.7 and ps5-payload-sdk. Set OO_PS4_TOOLCHAIN, PS5_PAYLOAD_SDK, LLVM_BIN and LLVM_CONFIG. Set LD_LIBRARY_PATH if required by the local LLVM binaries, then run bash build-psnhub.sh. The script builds the module, runs host tests, embeds it and builds the PS5 ELF.

OpenOrbis release: https://github.com/illusionyy/OpenOrbis-PS4-Toolchain/releases/tag/0.0.1.560-66f503f
PS5 payload SDK: https://github.com/ps5-payload-dev/sdk

## Component notices

- Menu base: ricardoofnl/cowboy-menu, revision 590e71d8e6aefb848103cab2cc9c4d5603301ef8. Original README and source headers are retained under menu/.
- Loader base: entity6/ps5-plugin-loader, revision a7a4724322adda1251817302f41a3ffbb1978450. Original README is retained under loader/.
- GoldHEN Plugin SDK: GoldHEN and contributors, MIT; copyright and licence are retained in third_party/GoldHEN_Plugins_SDK/LICENSE. HDE64 copyright headers are retained.
- OpenOrbis: OpenOrbis Team and contributors; toolchain is a separate build dependency.
- PS5 payload SDK: John Tornblom and contributors, GPL; toolchain is a separate build dependency. Integration source is supplied with this build.

Upstream component files retain their original terms and notices. PSN-HUB integration/branding does not replace upstream authorship.

[Download matching source](PSN-HUB-RDR2-Source.zip) · [GoldHEN SDK licence](GoldHEN-MIT.txt).
