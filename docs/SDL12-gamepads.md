# USB gamepads in SDL12-RTG on AmigaOS 3.1 and 3.2

**The minimum system version is unchanged.** On AmigaOS 3.1 you can use a joystick or CD32 pad through `lowlevel.library` V40 without installing USB. A USB pad needs a working host controller, USB stack and compatible class driver. Connect the pad before initializing `SDL_INIT_JOYSTICK`.

## Choosing a driver

| Driver | Requirements and hardware | Driver interface |
|---|---|---|
| [UniPad 0.12](https://github.com/LemaruX/unipad.class/tree/v0.12) | 68020+, AmigaOS 3.1+, Poseidon 6.0–6.2 or Neptune 6.3+. Xbox One, Series, 360, DualShock 3 and 4. The author also lists DualSense, pending a hardware test in this version. | `unipad.state` exposes both sticks, triggers from 0 to 1023, buttons and, from version 3 of the state structure, motor control. |
| [xbox360w 0.9.2](https://github.com/mariuszk911/x360w-class/tree/v0.9.2) | 68020+, AmigaOS 3.x, lowlevel V40+, Poseidon 6.x or Neptune. Xbox 360 (wired or with a receiver) and wired Xbox One. | `xbox360w.state` exposes both sticks, triggers from 0 to 255, buttons and vibration. |
| [Neptune HID](https://github.com/rondoval/neptune-usb-stack/blob/main/classes/hid/hid.class.c#L6824-L6890) | Requires a suitable device mapping in the HID class. | The `ReadJoyPort` extension returns two axes per port with values from 0 to 255. Motor support through `SetJoyPortAttrsA` depends on the configuration and pad. |

Poseidon uses `.class` files and Neptune uses the corresponding `.usbclass` files. [Neptune has its own class interface](https://github.com/rondoval/neptune-usb-stack#compatibility-with-poseidon). Neither gamepad driver version reviewed here supports Poseidon 4.x. UniPad supports selected USB receivers and has no Bluetooth support.

**Trigger resolution depends on the protocol.** UniPad preserves 10 bits for [Xbox GIP](https://github.com/LemaruX/unipad.class/blob/v0.12/src/gip.c#L67). For [XUSB](https://github.com/LemaruX/unipad.class/blob/v0.12/src/xusb.c#L14-L26) and [Sony](https://github.com/LemaruX/unipad.class/blob/v0.12/src/sony.c#L35-L40) it scales 8-bit samples to the same range.

## What the game sees

The [SDL12-RTG driver](../joystick/SDL_sysjoystick.c) exposes up to four devices in total. It checks occupied UniPad slots first, then xbox360w and the remaining lowlevel ports. It skips a pad’s digital duplicate on the port assigned by the class. A value of 255 means no port assignment. An unassigned pad still works through the full USB interface.

| SDL 1.2 input | UniPad and xbox360w |
|---|---|
| Axes 0–1 and 2–3 | Left and right sticks, X and Y. Up is negative and down is positive. Range −32768 to 32767. |
| Axes 4 and 5 | Left and right triggers. Released is 0 and fully pressed is 32767. |
| Hat 0 | D-pad with diagonals. Opposite directions on the same axis cancel out. |
| Buttons 0–6 | A, B, Start/Menu, Y, X, RB, LB in CD32 order. |
| Buttons 7–10 | Back/View, left stick click, right stick click, Guide. |
| Button 11 | UniPad only. Share or touchpad click when reported by the pad. |

SDL sends events for axis, hat and button changes. Unplugging a USB pad or removing the class clears its state on the next poll. Reconnecting a pad to the same slot of the same class restores control. To discover new slots, a different class or changed port assignments, close the joysticks and reinitialize the subsystem. [SDL 1.2](https://www.libsdl.org/release/SDL-1.2.15/docs/html/joystick.html) has no vibration API. The SDL driver leaves the motors off.

### Ports and older games

SDL reads the remaining ports in order 1, 0, 2, 3. SDL device names start numbering at 1, so `Port 2` means `ReadJoyPort(1)`. A joystick has two digital axes and two buttons. A CD32 pad has seven buttons. The HID extension exposes two analogue axes centred at 128 and seven buttons. The driver also recognizes analogue mode selected by the user and leaves port settings unchanged.

For a game that expects digital directions on axes 0 and 1, run this command in AmigaShell before starting the game.

```text
Set SDL_AMIGA_JOYSTICK cd32
```

This mode uses standard lowlevel reads. Assign the USB pad to a port and configure the class to present it as a CD32 pad. Run `Unset SDL_AMIGA_JOYSTICK` to restore automatic detection.

In automatic mode SDL skips digital port 2 or 3 if it reports the same device type as port 0 or 1 respectively. Some versions of lowlevel mirror a physical pad this way. For independent devices of the same type, explicitly select lowlevel ports with a command such as `Set SDL_AMIGA_JOYPORTS 123`. The variable accepts digits 0 through 3 and preserves the polling order. Full USB devices retain priority. `Unset SDL_AMIGA_JOYPORTS` restores automatic filtering.

## Testing on an Amiga

[gamepad-probe.c](../tests/gamepad-probe.c) is a standalone diagnostic client. Run the static version in AmigaShell from the directory containing the program. This build requires a 68020 or later with an FPU.

```text
Stack 1048576
gamepad-probe-static --watch >RAM:gamepad.log
```

Over about ten seconds, move each stick separately, squeeze both triggers gradually, check the D-pad and release the buttons. Without `--watch` the program records one sample. It leaves ports and motors untouched.

- `unipad.state` and `xbox360w.state` show SDK data for connected pads. `absent` means the class had no public semaphore at the time of the read. `slots` gives the slot count.
- `lowlevel[0..3]` shows system port states. `analog=x,y` appears only for a recognized analogue device.
- `SDL[i]` shows the game’s view. For CD32 the digits represent Red, Blue, Play, Yellow, Green, Forward and Reverse. The port number, SDK slot and SDL index are independent. Reads occur in sequence.

The [input-check example](../examples/input-check.c) shows both sticks, triggers and buttons for the first device. The left stick or D-pad moves the green marker. The orange dot tracks the right stick and the two bars below show the triggers.

### Building the probe and locating the headers

The standard [test build](../tests/build-tests.ps1) creates `tests/bin/gamepad-probe-static`. With `-Shared` it also builds `tests/bin/gamepad-probe-shared`. The shared client requires a `LIBS:SDL12RTG.library` matching its import archive. The public headers and vector table are unchanged.

AmigaDev supplies `libraries/lowlevel_ext.h`. The private class interface headers are in [joystick/amiga](../joystick/amiga/). No USB stack SDK is required.

- [unipad.h from release 0.12](https://github.com/LemaruX/unipad.class/blob/v0.12/include/unipad/unipad.h), Leigh “Lemaru” Russ, [MPL 2.0](../joystick/amiga/unipad-LICENSE.txt). [SDK guide](https://github.com/LemaruX/unipad.class/blob/v0.12/developer/unipad-dev.guide).
- [xbox360w.h from release 0.9.2](https://github.com/mariuszk911/x360w-class/blob/v0.9.2/Developer/include/xbox360w.h), Serkan, [MIT](../joystick/amiga/xbox360w-LICENSE.txt). [SDK guide](https://github.com/mariuszk911/x360w-class/blob/v0.9.2/Docs/DEVELOPER_GUIDE.md).

## Port tests before integration

The tests used a separate copy of the Amiga SDL FORK TEST GAMEPAD profile with Workbench 3.1, Exec 40.10, lowlevel.library 40.35, a 68060 with FPU, JIT disabled and P96 Workbench on a 32 MB Zorro III board. GCC 16 built the clients for a 68020 with FPU using -O2 and nix20. The profile had one emulated CD32 pad and a mouse on port 0. The diagnostic runs in AmigaShell without setting a video mode.

The static, shared and samples variants of the [joystick tests](../tests/joystick.c) ended with `PASS joystick`. Both probes detected Blue and Play with the pad held up and right. The static probe recorded 21 samples in `--watch` mode.

| Single pad state | ReadJoyPort(1) and ReadJoyPort(3) | SDL axes | SDL buttons | Samples |
|---|---|---|---|---|
| Right, up, Blue and Play | 0x10820009 | 32767, −32768 | 0110000 | 4 |
| At rest | 0x10000000 | 0, 0 | 0000000 | 5 |
| Left, down, Red | 0x10400006 | −32768, 32767 | 1000000 | 12 |

Port 3 mirrored port 1 in this configuration. Counting every additional port that reports CD32 could double the device count. Identical samples alone cannot prove that two ports refer to the same pad.

## Tests after integration

Both library variants and pixel readback from the example window passed on Workbench 3.1 in WinUAE. [Configuration, results and file hashes](../validation/2026-12-25-gamepads/README.md).

The [gamepad test](../tests/gamepad.c) publishes synthetic class state through Exec semaphores only in `--fixture` mode on the private test system. It checks controls, events, disconnection, invalid records, CD32 mode and duplicate filtering. The [joystick test](../tests/joystick.c) also supplies HID extension samples. Communication with physical pads and USB classes still needs hardware testing.
