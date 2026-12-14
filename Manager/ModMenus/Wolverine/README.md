# PSN-HUB | WOLVERINE

Author: **ItssJustAaron**. Experimental 0.1, native PS5 PPSA03671 v01.001.005, firmware 8.20 target.

Experimental build targeting firmware 8.20 and only the exact game ID/version listed. Other firmware is rejected by this build.

## Included options

- God Mode
- Infinite Health
- Infinite Materials — Mutually exclusive with Max XP / Levels.
- Infinite Special Attacks
- Infinite Fury
- Max XP / Levels — Mutually exclusive with Infinite Materials.

## Use

Run Marvel’s Wolverine PPSA03671 v01.001.005 in gameplay first, then press SEND. Wait up to 30 seconds for the welcome notification. Open/close with L3 + Square. The game is paused while this menu is open and resumes on close. The single ELF creates its own log/lock folder. No manual folders, artwork downloads, web server, HEN stack or ps5debug helper are needed. Do not send duplicate loaders. Restart the game before switching builds; reboot before replacing a resident overlay. Diagnostics: menu.log in the install directory and /system_tmp/psnhub_wolverine_shellui.log. Infinite Materials and Max XP / Levels use the same hook: turn one off before enabling the other.

Install/log directory: `/data/PSN-HUB/Wolverine/`. [Preview file](preview.html) — download and open in a browser; it runs simulated memory, not a console capture.

[Component notices and matching source](../../../Notices/Wolverine/README.md).
