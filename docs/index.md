---
title: QNAP fan control, LEDs and buttons for OpenMediaVault
description: >-
  Replace QNAP QTS with OpenMediaVault and keep your hardware working. A free,
  open source OMV plugin for QNAP NAS fan control (no more loud fans), status
  and disk LEDs, buttons, the front LCD, temperature graphs and alerts. Verified
  on the TS-253D and TS-877.
image: /images/banner.png
---

# Run OpenMediaVault on your QNAP, with quiet fans and working lights

Want to leave QNAP QTS for a free, open Linux NAS system? You can install
[OpenMediaVault](https://www.openmediavault.org/) (OMV) on most QNAP NAS
boxes. The catch: QNAP's fans, lights and buttons are run by a special
chip that a normal Linux system doesn't know how to talk to.

So after the switch the fans often scream at full speed (or don't speed
up when they should), the status and disk lights stay dark, and the
buttons do nothing.

**openmediavault-qnap fixes that.** It is a free plugin that adds a
**System › QNAP** section to the OMV web interface, so your QNAP behaves
the way it did under QTS. No command line needed.

![OpenMediaVault dashboard on a QNAP TS-253D with fan duty and temperature gauges](images/dashboard-gauges.jpg)

[Install the plugin](#install){: .btn }
[Moving from QTS to OMV](guide/qts-to-omv.md){: .btn }
[Moving a TS-877](guide/ts-877.md){: .btn }
[Source on GitHub](https://github.com/nader-eloshaiker/openmediavault-qnap){: .btn }

## What you get

- ✅ **Quiet fans that react to heat.** Smart Fan presets like QTS (Quiet,
  Normal, Performance), your own curve, or a fixed speed. The fans follow
  the CPU, the system sensors, your hard disks and SSDs.
- ✅ **Disks can still sleep.** The plugin never wakes a sleeping disk to
  read its temperature.
- ✅ **Lights that mean something.** The status light turns red or blinks
  when a fan fails or a disk or pool has a problem. Disk bay lights show
  activity and errors, and a sleeping disk's light gives a short flash
  every few seconds. Blink a bay's light to find the right disk.
  Dim the front panel at night.
- ✅ **Buttons and beeps.** Hold Reset to shut down or restart the NAS
  cleanly, or make the USB Copy and Reset buttons run an OMV task.
  Optional QTS-style beeps at boot and on problems.
- ✅ **See what's happening.** Live fan and temperature status, dashboard
  gauges and live charts, history graphs by hour, day, week, month and year.
- ✅ **Email alerts** when a fan stops, something overheats or a disk or
  pool fails, using OMV's own notifications.
- ✅ **QM2 expansion cards.** The card's fan follows its NVMe temperatures,
  and its slot lights work.
- ✅ **The front LCD** on models that have one (TS-877, TS-453A): name and status,
  temperatures, fans, CPU, memory and GPU use, pools and the IP address.
  You pick the pages and when it turns off, and the two buttons page
  through it.
- ✅ **Power settings**: what to do after a power cut, EuP mode, and a fix
  for QNAP boxes that hang on reboot under Linux.

See the [full feature list and screenshots](https://github.com/nader-eloshaiker/openmediavault-qnap#features).

## What's new

*January 2027.* **8.0.34** adds two live charts to the dashboard: your
temperatures (processor, case, disks, SSDs) and the fan power, over the
last 10 minutes. Turn them on under the dashboard settings, where they
are called "QNAP live temperatures" and "QNAP live fan power". They also
work in Atrium UI. This version needs OpenMediaVault 8.10 or later, so
update OMV first if you are on an older 8.x.

![Live temperature and fan power charts on the OMV dashboard](images/dashboard-live.jpg)

*December 2026.* **8.0.32** adds the TS-453A. Its front LCD works, the
bay lights follow the right disks, and bays 1 and 2 blink on disk
activity. The plugin also ignores one controller sensor that always reads
100 °C on this model and kept the fan at full speed. gianlucasullazzo
worked it out and tested it on the box ([#77](https://github.com/nader-eloshaiker/openmediavault-qnap/issues/77)).

**8.0.31**: when a fan stops, every other fan now runs
at full speed until it works again. Before, the plugin only beeped, set
the status light to red and sent an email, and that still happens. The
idea came from MaXGitteR ([#21](https://github.com/nader-eloshaiker/openmediavault-qnap/issues/21)).

**8.0.29** and **8.0.30** give the TVS-672XT its own fan map. Its CPU
fans follow the processor, and its case fans follow the drives and the
M.2 slots, with a floor that keeps both case fans spinning. Thanks to
MaXGitteR for measuring it.

**8.0.28** brings new versions of the two drivers the
plugin is built on, qnap8528 1.30 and qnap-qm2 1.2. They fix crashes when
a driver unloads, use less processor time and report failed fans. After
the update, open **System › QNAP › Drivers** and click **Set up drivers**
once. If the NAS got a new kernel since it last started, restart it so
the new driver loads.

**8.0.27** fixes problems that owners of other models found:

- Healthy disks no longer show a red bay light on models whose bays have
  no green light of their own, such as the TS-464, TS-462, TS-664,
  TS-453D and TS-453D mini. Found by Kustonium ([#67](https://github.com/nader-eloshaiker/openmediavault-qnap/issues/67)).
- The TS-453D mini shows its model name and lights the right bays
  (danielcwilson, [#9](https://github.com/nader-eloshaiker/openmediavault-qnap/issues/9)).
- The TVS-672XT bay lights follow its port order, and its front LCD can
  be turned on (MaXGitteR, [#21](https://github.com/nader-eloshaiker/openmediavault-qnap/issues/21)).
- The drivers now build on the Debian backports kernel (NUTonAPCuser,
  MaXGitteR and flem77, [#30](https://github.com/nader-eloshaiker/openmediavault-qnap/issues/30), [#8](https://github.com/nader-eloshaiker/openmediavault-qnap/issues/8)).

Thank you to everyone who sent a report. If your model has more than one
set of fans, the **Fan sensors** page has **Copy map**. Paste it in a
[Fan sensor map](https://github.com/nader-eloshaiker/openmediavault-qnap/issues/new?template=fan_map.yml) issue, and your
model can get its own built-in map.

## Already using the plugin? Updates have changed

*November 2026.* From version **8.0.11**, the plugin updates itself
through **System › Update Management**, like any other OMV package.
Versions before 8.0.11 don't know about this yet, so they won't show new
versions there. Check yours under **System › Plugins** (look for
`openmediavault-qnap`).

If you're on 8.0.10 or older, switch over once, either way:

- **One command:** log in to the NAS as root and run the command in
  [Install](#install) below. On a NAS that already has the plugin
  it updates the plugin and drivers and keeps your fan and LED settings.
- **Web interface:** download the latest `.deb` from the
  [latest release](https://github.com/nader-eloshaiker/openmediavault-qnap/releases/latest)
  and upload it under **System › Plugins › Upload**, then click
  **Install**. If **System › QNAP › Drivers** then offers **Set up
  drivers**, click it to update the drivers too.

After that, new versions appear in **Update Management** on their own.

<a id="quick-start"></a>

## Install

Install the plugin **once**, with one of the two ways below. After that,
every new version arrives in **System › Update Management** on its own,
like any other OMV update. You never need to download it again.

You need OpenMediaVault 8.10 or later already installed on your QNAP. If you are still
on QTS, start with a guide:

- **[Simpler models](guide/qts-to-omv.md)** (TS-253D, TS-251D, TS-453D and
  similar): step by step, no Linux needed.
- **[Bigger models](guide/ts-877.md)** (TS-877 and similar): how I moved
  a TS-877 with ZFS and Docker apps, the problems I hit and the fixes.

> **Installed before December 2026?** The project moved from
> `omv-qnap-plugin` to `openmediavault-qnap`, and the old update address is
> gone, so Update Management shows an error for it. Run the command below
> once; it moves your NAS to the new address and updates the plugin.

**One command (recommended).** Log in to the NAS as root (at its keyboard, or with
`ssh root@NAS_ADDRESS` from your computer) and run:

```sh
wget -O - https://nader-eloshaiker.github.io/openmediavault-qnap/install | bash
```

It installs the drivers first and goes on only if the driver recognises
your QNAP model; on any other machine it removes what it added. Then it
installs the plugin and turns on fan control. Then reload the OMV web page and
open **System › QNAP › Status** to listen to your NAS go quiet.

The script counts each new install with one anonymous hit, so I can see
how many people use the plugin. Nothing about your NAS is sent. To skip
it, end the command with `| bash -s -- --no-count` instead of `| bash`.

**Or with the web interface only:**

1. Download **one file**, `openmediavault-qnap_<version>_all.deb`, from the
   [latest release](https://github.com/nader-eloshaiker/openmediavault-qnap/releases/latest).
2. In the OMV web interface open **System › Plugins**, click **Upload**,
   choose the file, then select the plugin and click **Install**.
3. Open **System › QNAP › Drivers** and click **Set up drivers**. It
   installs the drivers and everything they need, and turns on fan control.
4. Open **System › QNAP › Status** and listen to your NAS go quiet.

The plugin adds its own update source when it installs, so this way
gets updates through **System › Update Management** too. Use the
release page only for this first install.

## Questions

### Will it work on my QNAP model?

It is fully tested on the **TS-253D** (with a QM2-2P-244A-A1 card) and
the **TS-877**, which has two fan groups, ten bays and a front LCD. The
plugin is built on the open source
[qnap8528](https://github.com/0xGiddi/qnap8528) driver, which supports
well over a hundred Intel and AMD based QNAP models, for example the
TS-251D, TS-451D, TS-453D, TS-464, TS-473A, TS-673A, TS-873A and many
TVS models. The plugin finds your hardware on its own, so these
should work. Owners have also reported on a TS-453A, TS-453D mini,
TS-464 and TVS-672XT, and their fixes are in 8.0.27 to 8.0.32.
[Tested models](hardware/models.md) lists what has been checked.

If you try it on another model, a short
[test report](testing/model-testing.md) helps everyone. ARM based QNAP
models are not on the driver's list.

### Is it safe? What happens if something goes wrong?

The plugin is designed to fail safe. If its service stops or crashes, the
case fans go to **full speed**, so the NAS is loud but never too hot.
If one fan stops, the other fans run at full speed until it works again.
It also watches for a stopped fan and for temperatures that get too high,
and emails you. It only uses the open source drivers and never runs
QNAP's own programs.

### Do I need Linux skills?

Not for the plugin: you install it with one copy-and-paste command, or
entirely in the OMV web interface, and you set it up in the web interface.
Installing OpenMediaVault itself takes a USB stick, a keyboard and a
screen (or some patience). The
[guide](guide/qts-to-omv.md) walks you through it.

### My QNAP won't boot OMV from its internal disks

Some x86 QNAPs, like the TS-877, have a BIOS with no SATA boot driver, so
OMV on an internal disk or M.2 SSD won't start. See
[Boot Bridge](https://nader-eloshaiker.github.io/boot-bridge/): a USB
stick that finds OMV on the internal disks and starts it. It is tested on
the TS-877 only so far.

### Can I go back to QTS?

Usually, yes. On most models QTS lives on a small flash chip inside the
NAS, and OMV is installed on a separate drive, so QTS stays where it is.
Your data disks are set up fresh for OMV, though, so back up your data
before you switch, and again before you switch back. The
[guide](guide/qts-to-omv.md) has the details.

### I put an NVIDIA graphics card in my QNAP. Is there a plugin for it?

Yes: [openmediavault-nvidiamanagement](https://nader-eloshaiker.github.io/openmediavault-nvidiamanagement/)
shows the card's load, memory and temperature and the programs and
containers using it, warns before a kernel update leaves the card
without a driver, and installs NVIDIA's driver with one click. It works
alongside this plugin.

### Is it free?

Yes. It is free and open source under the GPL-3.0 license, like
OpenMediaVault and the drivers it uses. It is a community project, not
affiliated with QNAP.

### Where do I get help or report a problem?

Read what other owners are saying, ask questions and share your results
on [Reddit (r/qnap)](https://www.reddit.com/r/qnap/comments/1xcasqd/openmediavaultqnap_fan_control_leds_and_buttons/) or in the
[OpenMediaVault forum thread](https://forum.openmediavault.org/index.php?thread/59641-openmediavault-qnap-fan-control-leds-and-hardware-settings-for-qnap-nas-omv-8-te/). Bugs and model test reports go
to [GitHub issues](https://github.com/nader-eloshaiker/openmediavault-qnap/issues).
Developers can start at the [documentation index](README.md).

### Where can I read more?

The story of why and how it was built, written for QNAP owners thinking
about leaving QTS: [Run OpenMediaVault on your QNAP NAS: quiet fans,
working LEDs and buttons](https://medium.com/@nader.eloshaiker/run-openmediavault-on-your-qnap-nas-quiet-fans-working-leds-and-buttons-92e8fa514411) on Medium.
