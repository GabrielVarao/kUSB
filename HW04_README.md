# kUSB HW-04 — Controlled USB HID + SPI OLED integration

This source bundle was prepared from the uploaded `kUSB.zip` on 2026-11-18.
The ordinary `kusb_s3` and `kusb_wokwi` configurations remain unchanged.

## What is new

- `src/hid_transport.cpp` / `include/hid_transport.h`: switch between mock and real HID.
- `src/script_executor.cpp`: character-at-a-time physical HID output; STOP can be checked between characters; mock path stays as before.
- `src/main.cpp`: BOOT long press + release explicitly starts the fixed, benign demo; pressing again during execution aborts. No autorun.
- `src/oled_status.cpp`: physical OLED status on the shared SPI bus.
- `include/board_config.h`, `src/oled_spi_backend.cpp`, `src/spi_bus.cpp`: use the HW-02 confirmed OLED CS GPIO39 (not GPIO9); SPI at the tested 1 MHz.
- New `kusb_hw04` PlatformIO environment; older environments and isolated smoke tests retained.

## Requirements / important caveats

1. Only use on the already verified ESP32-S3 hardware and your own PC.
2. This environment intentionally disables USB CDC on boot so the HID descriptor is registered **before** `USB.begin()`. **The COM6 serial monitor will not be available** while this firmware is running; `Serial` logs go to ESP32 UART0 instead.
3. The OLED should show `kUSB | DISARMED`, `USB: USB HID`, `SD: ...`, `HOLD BOOT 1.2S`.
4. Open Notepad and focus its empty editing area. **Hold BOOT at least 1.2 s and release**. It runs the fixed internal demo: `Hello kUSB`, then after a delay `Executor finished`, then Enter.
5. **Press BOOT again while RUNNING** to STOP immediately. A long hold in the ERROR state resets to DISARMED, without starting a script.
6. No SD autorun. The normal `kusb_s3` build still uses the mock transport.
7. HID ASCII output uses Arduino's US keyboard layout by default. On Swiss German Windows, text and symbols may not match. Keyboard-layout support is a separate follow-up.
8. Recheck OLED D/C GPIO8 and RST GPIO14 against the final PCB if a later board revision changes them.
9. This code has been statically inspected but **not compiled or hardware-tested in this environment**. PlatformIO runs on your Windows PC.

## Commands (Windows PowerShell)

```powershell
cd C:\Users\gabri\Projects\kUSB
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e kusb_hw04
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" device list
# Replace COMx with the CURRENT bootloader or firmware COM port.
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e kusb_hw04 -t upload --upload-port COMx
```

Use BOOT + RESET to enter the ROM download mode if no COM port is visible after firmware reboot. To restore the familiar serial console, upload `kusb_s3` (which keeps USB HID disabled).

## Before merging into main

- Verify the real board's SD and OLED can share SPI during status updates.
- Confirm physical STOP on BOOT GPIO0 is suitable for the final UI.
- Add keyboard locale mapping and more DuckScript keycodes, with unit tests.
- Establish a production device interaction model for script selection that does not rely on UART commands.
