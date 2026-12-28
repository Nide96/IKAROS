# Using a simulator radio with IKAROS

[Français](README.md) · [Flight controls](../../README.en.md#controls)

**DJI RC-N or FPV controller?** [Check the model and USB setup](../after-050/README.en.md#flying-with-a-dji-controller-on-linux) before calibrating. An RC-N uses an opt-in serial connection. Linux must expose FPV 2 and 3 as joysticks.

**Radio** sets up the physical sticks. **Flight** selects the flight mode and camera. Fly GPS in first person, switch to Sport and then Acro, all with the same stick layout.

![Launcher showing a virtual eight-axis radio in Mode 3](radio-profile-en.png)

## First setup

1. For USB, use a data cable and select **Joystick** or **Simulator** on your radio. For Bluetooth, pair the transmitter with the computer first. For a USB receiver, pair the transmitter with the receiver.
2. Open **Radio** and use the **Device** arrows to switch from **Auto · Gamepads** to your device. Match the stick layout to the table below.
3. Choose **Self-centering** for a spring-loaded throttle or **Rest at bottom** for a throttle that stays where you leave it. Increase the dead zone slightly if a centered stick drifts.
4. Choose **Calibrate sticks**. Confirm the rest position and then the eight stops shown on screen. Move one axis at a time and keep all other controls at rest. Hold each position and press **Enter** or click **Confirm position**.
5. Check that the two dots follow your movements. **−A2** means IKAROS corrected the polarity of channel two. **−100%** at the bottom describes physical travel before applying flight curves. **Save** before leaving the tab.
6. In **Flight**, choose the launch site, flight mode and camera. Follow the on-screen prompt at startup. If the game is waiting for input, move both sticks along both axes and return them to rest.

[Calibration step](radio-wizard-en.png) · Launcher screenshots use a virtual controller.

## Connection and switches

Check the link, axis count and button count under the device name. **USB** describes the computer side of a link, which may include a USB receiver. The launcher shows **Bluetooth** when it detects that bus and **Wireless · USB** when SDL reports a wireless link on USB. When [SDL connection information](https://wiki.libsdl.org/SDL3/SDL_JoystickConnectionState) is limited, the launcher shows **Wired**, **Wireless** or **Unknown**. **Virtual** identifies an SDL virtual device.

After calibration, open **Radio → Switches**. This requires at least one button or extra axis. Select a row, then press a button or flip a switch to its desired active position. Check **Idle** and **Active** in the input monitor without affecting the flight. Click **Save**.

![Two buttons and one auxiliary axis assigned to the three flight actions](radio-switches-en.png)

| Action | Behavior |
|---|---|
| Arm / disarm | Once assigned, activate on the ground with sticks at rest before taking off. Lower the throttle for **Rest at bottom**. Activate again to disarm on the ground. This switch is ignored in the air. |
| Next flight mode | Like **F**, cycle through GPS, Altitude, Angle, Acro and Sport. Lesson and trial restrictions still apply. |
| Reset flight | Like **R**, restart the flight. Arm again before taking off from the ground if arming is assigned. |

A held switch triggers only once. To repeat an action, return the switch to its idle position and activate it again. A switch already active at connection or during pause does not trigger on resume. Landing disarms the drone.

One input can only control one action. The four flight axes are reserved. **Esc** cancels listening. Choose **Clear** or press **Delete**, then **Save**, to free an input. Unassigned arming preserves normal takeoff behavior, including on older profiles.

## Stick layouts

All four [standard layouts](https://www.rc-airplane-world.com/rc-transmitter-modes) work with GPS, Altitude, Angle, Acro and Sport. The main guide uses Mode 2.

| Layout | Left ↔ | Left ↕ | Right ↔ | Right ↕ |
|---|---|---|---|---|
| Mode 1 | Yaw | Pitch | Roll | Throttle |
| Mode 2 | Yaw | Throttle | Roll | Pitch |
| Mode 3 | Roll | Pitch | Yaw | Throttle |
| Mode 4 | Roll | Throttle | Yaw | Pitch |

Moving a non-centering throttle to the other stick requires recalibration. **Rest at bottom** sets the startup and resume position. The [throttle response](../../README.en.md#throttle-settings-for-angle-and-acro) remains independent. Choose **Raw** in the Acro profile if you want direct throttle.

## Switching devices

- Select **Auto · Gamepads** and save to restore the previous behavior. Individual profiles are kept.
- **Esc** cancels calibration. Outside the wizard, **Discard changes** reloads your saved selection. Leaving the tab discards unsaved edits.
- **Controls → Calibration & Acro profile**, then **Tab**, still controls rates, curves, intentional reversals and camera settings. The original FPV physics presets are unchanged.
- Losing the device pauses manual flight. Reconnect that device, resume and return the sticks to rest. No other gamepad automatically takes over. The keyboard remains available.

## Compatibility and limits

SDL3 must expose at least four independent analog axes on one device. A gamepad mapping is optional. The wizard learns channel order, direction and travel. On generic joysticks, use the keyboard for other commands. Serial-only connections, two separate devices and proprietary outputs without a joystick interface do not directly provide these four channels.

IKAROS stores the selection in `local/rc-selected.cfg` and individual calibrations in `local/rc-<id>.cfg`. It checks device identity and axis count. If two devices cannot be distinguished, disconnect one. Recalibrate after changing the transmitter channel order.

Both renderers share the same conversion before the existing response curves and flight physics. CPU tests cover [the wizard](../../tests/rc_menu.cpp), [selection and reconnection](../../tests/rc_profile.cpp), [connections, layouts and FPV presets](../../tests/rc_layout.cpp), [switches](../../tests/rc_switches.cpp) and [pause and resume in both engines](../../tests/rc_flight.cpp). Physical USB and Bluetooth radios still need hands-on validation.
