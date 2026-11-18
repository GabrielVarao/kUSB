# kUSB HW-05 – Safe named keys, modifiers and Swiss keyboard layout

This patch builds on the successful HW-04 hardware upload and physical-button test.
It **does not** enable autorun or execute scripts from SD automatically.

## Build

```powershell
cd C:\Users\gabri\Projects\kUSB
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e kusb_hw05
```

## Flash and test (only on your own computer)

1. Open **Notepad**, create an empty document and click inside it.
2. Enter the ESP32-S3 ROM downloader via BOOT + RESET if the board only appears as a HID keyboard.
3. Find the bootloader COM port using `platformio device list`.
4. Upload via `platformio run -e kusb_hw05 -t upload --upload-port COMx`.
5. Let the board reboot normally. Status: `DISARMED`, OLED active, USB HID.
6. Hold BOOT ~1.2 seconds then release; never test this in PowerShell/Terminal.
7. Press BOOT briefly during a running demo to STOP; unplug USB if anything unexpected happens.

### Expected Notepad output (Windows German/Swiss-German layout)

```text
kUSB HW05 keyboard ready
Backspace
CH layout check
SHIFT 1 becomes plus: +
```

If the host keyboard layout is **US**, change `LAYOUT CH` to `LAYOUT US` in `src/script_executor.cpp`'s `KUSB_HW05_DEMO` demo, then rebuild. In US layout, `SHIFT 1` produces `!`.

The fixed demo does **not** test modifier shortcuts such as CTRL+A. They are implemented as DuckScript commands but should be tested separately in a safe editor and after microSD is connected.

## DuckScript features added

- `LAYOUT CH`, `LAYOUT US` (also `KEYBOARD_LAYOUT`)
- `TAB`, `ESCAPE`, `BACKSPACE`, `DELETE`, `SPACE`
- `HOME`, `END`, `INSERT`, `PAGEUP`, `PAGEDOWN`
- `UP`, `DOWN`, `LEFT`, `RIGHT`
- `F1` through `F12`
- `CTRL A`, `CTRL SHIFT S`, `ALT F4`, `GUI R`, `SHIFT TAB`
- `CTRL+SHIFT+S` alternate syntax
- `KEY F5` explicit named-key syntax
- Original `STRING`, `STRINGLN`, `ENTER`, `DELAY`, `DEFAULT_DELAY` preserved

## Known limits

- Only printable ASCII is supported in `STRING`/`STRINGLN` (no umlauts/Unicode yet).
- Swiss keyboard mapping follows `ch(basic)` on ISO keyboards. Host OS layout and dead-key settings may differ; verify symbols before using real scripts.
- Named keys wait 25 ms before releasing, and STOP releases them immediately.
- `USBHIDKeyboard::pressRaw` does not give end-to-end host acknowledgement.
- BOOT is also GPIO0; keep it released during reset to boot normally.
- Missing SD card appears `SD: NOT READY`, not a definitive hardware failure.

## Files changed

- NEW `include/keymap.h`, `src/keymap.cpp`
- Updated parser, USB backend, transport, script executor, OLED status and PlatformIO environments
- Updated Script Studio quick validator, syntax highlighting, and command builder

## Validation completed in this archive

- Host C++ tests for parser, named combinations, CH/US key mapping: PASS
- All four existing SD scripts pass preflight validation: PASS
- Modified C++ modules pass host-side syntax checks for both real-HID and Wokwi build flags: PASS
- `node --check` for Script Studio JavaScript: PASS
- **Full PlatformIO compile and on-device test: NOT RUN here. Run them on Windows before flashing.**
- `kusb_hw05` isolated test environment; Wokwi and `kusb_s3` remain available
