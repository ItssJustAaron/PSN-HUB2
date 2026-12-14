# PSN-HUB | BLACK FLAG RESYNCED

Author: **ItssJustAaron**. Experimental 0.1, game 01.006.038, native PS5 PPSA28183, firmware 8.20 target.

Experimental build for firmware 8.20 and the exact game ID/version listed. Local build, patch-engine and mock-backend checks passed. Other firmware is rejected by this build.

## Included options

- Infinite Health
- Infinite Breath
- Infinite Ship Health
- Max Reales, Items & Resources — Amounts update after buying, using or spending.

## Use

Run Black Flag Resynced PPSA28183 v01.006.038 in gameplay first, then press SEND. Wait up to 30 seconds for the startup notification. Open/close with L3 + Square. The game is paused while the menu is open and resumes when closed. The single ELF creates its own log/lock folder automatically; no manual files, web server, HEN stack or ps5debug helper are needed. Do not send duplicate loaders. Restart the game before switching builds; reboot before replacing a resident overlay. Read menu.log in the install directory and /system_tmp/psnhub_blackflag_shellui.log if loading fails. Reales/items/resources update after buying, using or spending. Turning that option off does not restore amounts already changed.

Install/log directory: `/data/PSN-HUB/BlackFlag/`. Open the [interactive preview](preview.html) in a browser after downloading it. The preview uses simulated memory and is not a console screenshot.

[Component notices and matching source](../../../Notices/BlackFlag/README.md).
