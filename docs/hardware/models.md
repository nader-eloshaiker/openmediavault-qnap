# Tested models

Models the plugin has been run on, and what was checked. Any model
[qnap8528](https://github.com/0xGiddi/qnap8528) supports should work,
since everything is discovered at runtime; this table records evidence,
not a whitelist. To add a model, follow
[../testing/model-testing.md](../testing/model-testing.md).

**Status:** *verified* = every row checked on hardware by the maintainer;
*reported* = a tester's model test report, part 2 included; *partial* =
read-only report or some checks only; *planned* = researched from upstream
sources, not run yet.

| Model | QM2 card | Plugin | Status | Fans | LEDs | Buttons | Notes | Source |
|-|-|-|-|-|-|-|-|-|
| TS-877 | — | 8.0.12 | verified | 2 groups: `pwm7` CPU fans, `pwm1` case fans; stall 15, restart 30 | status, hdd1-6, ssd1-2, m2ssd1-2 (bay map by controller port); no hardware activity blink on bays | Reset = BTN_1, USB Copy = BTN_2; LCD Enter/Select | LCD on ttyS1 (8.0.14); EC temp1 = CPU, temp7 component sensor | [ts-877.md](ts-877.md) |
| TS-253D | QM2-2P-244A-A1 | 8.0.0 | verified | 1 group, stall measured | status, 2 bays, QM2 slots | Reset = BTN_1, USB Copy = BTN_2 | reference box | [ts-253d.md](ts-253d.md) |
| TS-253D | — | 8.0.10 | partial | 1 group | status, 2 bays | — | a second unit, on the Debian backports kernel; the drivers build after the backports headers fix (8.0.27) | [#8](https://github.com/nader-eloshaiker/openmediavault-qnap/issues/8), flem77 |
| TS-453D mini | — | 8.0.10 | reported | 1 group: `pwm1` sweep, fan stops at pwm 10 and restarts at 255 | status, hdd1-4: bay 1 = ata3, bay 2 = ata4 (8.0.27); bays 1-2 have no green LED (8.0.27) | Reset = BTN_1, USB Copy = BTN_2 | the driver finds it by the mainboard alone; model name fixed in 8.0.27 | [#9](https://github.com/nader-eloshaiker/openmediavault-qnap/issues/9), danielcwilson |
| TS-453A | — | 8.0.31 | partial | 1 group (`pwm1`); EC temp8 always reads 100 °C and is ignored (8.0.32) | status (red, blinking red, rebuild blink), hdd1-4 by controller port: bay 4 is on its own controller (ata7), bay 3 inferred (8.0.32); activity blink on bays 1-2 only, the bays with `has_active` | — | LCD on ttyS1: text, backlight timeout and button wake checked (8.0.32); mainboard 70-0QX850130 | [#77](https://github.com/nader-eloshaiker/openmediavault-qnap/issues/77), gianlucasullazzo |
| TS-464 | — | 8.0.26 | partial | 1 group; the default map fits: CPU, EC temp1/temp6, drive bays and M.2 all on `pwm1` ([#72](https://github.com/nader-eloshaiker/openmediavault-qnap/issues/72)) | hdd1-4 have no green LED: the hardware lights green, the plugin sets only fault and Locate (8.0.27) | — | — | [#67](https://github.com/nader-eloshaiker/openmediavault-qnap/issues/67), Kustonium |
| TVS-672XT | — | 8.0.10 | partial | 2 groups: `pwm7` fan7-8 CPU fans (CPU); `pwm1` fan1-2 case fans (drive bays, M.2, EC temp6/temp7, the only EC sensors), floor PWM 77 so both keep spinning; built-in map from 8.0.29, M.2 on `pwm1` from 8.0.30 | status, hdd1-6 in reverse port order: bay 1 = ata6 (8.0.27); m2ssd1-2, ident | — | LCD on ttyS1, same commands as the TS-877 (8.0.27, not yet run with qnapd) | [#21](https://github.com/nader-eloshaiker/openmediavault-qnap/issues/21), [#13](https://github.com/nader-eloshaiker/openmediavault-qnap/issues/13), MaXGitteR |
