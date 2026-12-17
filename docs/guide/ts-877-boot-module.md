# The TS-877 boot module (DOM) and its header

The TS-877 has a small QNAP boot module inside: a USB disk on module
(DOM) that holds QTS. After the move to OpenMediaVault it has no use, and
it makes every start from power-off about a minute slower. This page
shows how to take it out and put a USB stick with the boot files on its
header (`DOM1`) with a cable. The result: the BIOS gets to the boot menu
in about 5 seconds instead of 72, and QTS cannot start by accident.

The boot files on the stick are [Boot Bridge](https://nader-eloshaiker.github.io/boot-bridge/), the
boot image from step 5 of the [TS-877 guide](ts-877.md#5-install-omv-and-make-it-boot).

> **Warning:** These notes describe one TS-877. Other models can use a different header or a different pin
> order. Measure your own board before you connect anything. A plug that is turned 180° connects +5 V to ground.
> There is no warranty.

QNAP, QTS and TS-877 are trademarks of QNAP Systems, Inc. openmediavault-qnap and Boot Bridge are not
related to QNAP, and QNAP does not support them.

## The boot module

- An Apacer 4 GB USB disk on module (DOM), from about 2017, part number `AP-UM004GR13CS-2MST`. Linux shows it as
  model `USB DISK MODULE`, 3.8 GB.
- It is horizontal: its board lies flat, parallel to the motherboard. Its socket is on the underside of its
  board, at a right angle to the board, and pushes straight down onto the header.
- The socket is a 2 × 5 female socket at 2.54 mm. Pin 9 is blocked (the key of the USB 2.0 header standard).
- Apacer's datasheet ("USB-Disk Module II Plus", spec rev 2.2, Type C, "Standard 90 Degree Mounting Screw")
  gives: pin 1 +5 V, pin 3 USB D-, pin 5 USB D+, pin 7 ground, pin 9 key (blocked). Pins 2, 4, 6, 8 and 10 are
  not connected. This is port 1 of the standard internal USB 2.0 header.
- **Find pin 1 on the module:** it is in the same row as the blocked hole, at the other end of that row. The
  `CN1` print on the module is the name of the connector, not a pin number.
- The module has a write-protect jumper.

![The socket of the boot module, from the hole side: "CN1" at the top left, and the blocked hole (pin 9) at the right end of the top row. Pin 1 is at the left end of the same row.](../images/ts-877-dom/boot-module-socket.jpg)

![The label of the boot module: model AP-UM004GR13CS-2MST. The serial number is blacked out.](../images/ts-877-dom/boot-module-label.jpg)

On the TS-877, fans sit directly above the module. A replacement must also lie flat. A vertical module does not
fit.

## The header on the motherboard (`DOM1`)

- 2 × 4 pins at about 2.54 mm: pins 1 to 8 only. There is no pin 9, no pin 10, and no key.
- The silkscreen shows the pin numbers. The odd pins (1, 3, 5, 7) are in one row.

![The DOM1 header with the boot module removed: 2 × 4 pins and no key. The odd pins are in the right column, with pin 1 at the bottom, near the M.2 slot NGFF1.](../images/ts-877-dom/dom1-header.jpg)

Meter test (the NAS off and unplugged):

| Test | Result | Meaning |
|---|---|---|
| Pin 7 to pin 8 | Open | The two rows are not the same signals. |
| Pin 1 to pin 2 | Open | |
| Pin 7 to the chassis | Closed | Pin 7 is ground (port 1). |
| Pin 8 to the chassis | Open | Pin 8 is not ground. Port 2 is not connected. |

**Result:** `DOM1` has **one USB port** (pins 1, 3, 5, 7), in the standard layout. The boot module uses the same
pins.

> **Caution:** The header has no key. A 9-pin plug fits in both directions. Turned 180°, it connects +5 V (pin
> 1) to ground (pin 7). Before the first start, mark pin 1 on the board and on the plug, and check that they
> agree.

A cable with two USB sockets for a 9-pin header gives only one working socket on `DOM1`. For two USB devices on
`DOM1`, you need a USB hub with a hub chip, not a passive splitter.

## A USB stick on `DOM1` (tested 2026-12-17)

The boot module was removed, and a USB stick with Boot Bridge was connected to `DOM1` with a cable. **Result:
the slow start from power-off is gone.** The old boot module caused it, not the QNAP firmware. See test 8 of the
[Boot Bridge test log](https://nader-eloshaiker.github.io/boot-bridge/qnap-ts-877/test-log-2026-12.html).

### The cable

A "9-pin USB 2.0 header to USB-A female" cable, with one USB-A socket. Its plug is a 2 × 5 female socket at
2.54 mm, with no blocked hole. Five wires go into one row of the plug: red (+5 V), white (D-), green (D+), black
(ground) and a thick black wire (the shield).

![The plug of the cable: five wires in one row of the 2 × 5 plug, with no blocked hole.](../images/ts-877-dom/cable-plug-wires.jpg)

> **Caution:** A single-socket cable can be wired for port 1 or for port 2 of the header. `DOM1` has only port 1.
> A cable for port 2 is the mirror image of the boot module. It does not fit `DOM1` in any direction:
>
> - Wires on the odd pins: the shield wire is on pin 1 (+5 V), and red hangs past the end of the header. The
>   shield usually connects to ground in the USB socket, so this can connect +5 V to ground.
> - Turned 180°: red is on pin 2. Nothing is connected, and the stick gets no power.

**Check the cable against the boot module before you connect it.** Hold both with the holes toward you. Turn
them so that the wired row of the plug and the blocked row of the module are on the same side.

- **Red at the same end as pin 1 of the module:** the cable is for port 1. It fits `DOM1` the same way as the
  module.
- **Red at the other end:** the cable is for port 2. Move the wires (see below), or use a different cable.

The cable of this test was for port 2.

![Before the move, from the hole side: the cable plug (left) beside the boot module (right). The cable is the mirror image of the module.](../images/ts-877-dom/cable-port2-beside-module.jpg)

### Move the wires to the other row

Each wire has a metal contact. A small latch in a window on the side of the plug holds each contact.

1. Move one wire at a time. Start with red.
2. Lift the latch with a needle, about 0.5 mm. Some plugs have a plastic tongue, and some have a metal tongue on
   the contact. Then pull the wire out gently.
3. Turn the contact 180° around the wire, so that its catch faces the latch of the other row.
4. Push it into the hole straight across, in the same position along the plug, until it clicks.
5. Pull the wire gently. It must not move.
6. Do the same for the white, green, black and shield wires.

> **Caution:** Do not lift the latch too far. A broken latch cannot hold the contact.

After the move, the plug must look like the module: the wires in the row of the blocked hole, the shield at the
blocked end, and red at pin 1.

![After the move: the five wires are in the other row of the plug.](../images/ts-877-dom/cable-after-move.jpg)

### Before the first start

1. Pull each wire gently. Each contact must stay locked.
2. Measure from the red wire's hole to the black wire's hole with a meter. It must be open (no short).
3. Put the plug on `DOM1` with red on pin 1. The shield hole hangs past pin 7. The other row of the plug stays on
   pins 2 to 8, which are not connected.

### The result

| | Boot module (2017) | USB stick in a rear port | USB stick on `DOM1` |
|---|---|---|---|
| Firmware time from power-off | 108.9 to 112.8 s | 51.5 and 52.7 s | **42.2 s** |
| BIOS start-up screen to rEFInd (stopwatch) | about 72 s | | about 5 s |
| USB speed | USB 2.0 | 5 Gb/s | 480 Mb/s (USB 2.0) |

USB 2.0 is not the cause of a slow start. The stick on `DOM1` runs at USB 2.0 speed, and it starts faster than
the same stick in a USB 3.0 port.

Other effects:

- With the boot module removed, QTS cannot start by accident. The firmware removed the entry of the module from
  the boot order by itself.
- The firmware added an active legacy entry for the new stick, after the EFI Shell. In that place it does no
  harm. After each USB change, check the boot order (see [the Boot Bridge install guide](https://nader-eloshaiker.github.io/boot-bridge/install.html)).
- Keep the removed module in an anti-static bag, with a note that it holds QTS. Put it back to return to QTS.

![The BIOS Boot page after the change: stick A, stick B, the EFI Shell, then the new legacy entry of the stick. The boot module is gone from the list.](../images/ts-877-dom/bios-boot-order-dom1.jpg)

## Other replacements for the boot module

Other devices for `DOM1` that were not tested:

| Option | Notes |
|---|---|
| Industrial horizontal USB DOM, for example Innodisk USB EDC Horizontal 2SE3 (SLC) | The same shape as the original. Order the standard type with a 9-pin 2.54 mm connector, not the low-profile type with 2.0 mm. Expensive in small quantities. The older 2SE2 series is end of life. |
| Used industrial horizontal USB DOM (for example ATP "Big 9-pin") | Cheaper. Ask the seller for the dimensions. Test the full capacity before use. |
| An adapter board and a small USB stick | The cheapest. Use an adapter whose board lies flat and parallel to the motherboard, with the 2 × 5 socket on its underside, like the DOM. The USB-A socket must lie flat, so that the stick lies flat under the fans. Many "90°" adapters stand up from the header: they do not fit under the fans. |

For any option:

1. Check the height against the space under the fans.
2. If the device or cable has its own wiring, check with a meter that the USB socket connects to pins 1, 3, 5
   and 7.
3. Mark pin 1, and check the direction before the first start.
4. Put Boot Bridge on the device the same way as on a USB stick, with its own disk ID (see the
   [Boot Bridge install guide](https://nader-eloshaiker.github.io/boot-bridge/install.html#put-a-usb-stick-on-the-boot-module-header)).
5. Time a start from power-off.
