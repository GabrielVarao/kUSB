# kUSB HW06 – Real Script Studio on the ESP32-S3

## What this build does

- Creates a **local, WPA2-protected Wi-Fi access point** named `kUSB-XXXXXX`.
- Generates a **per-board random AP password**, stored in NVS. The OLED shows
  SSID and password for the first 30 seconds. A short BOOT tap shows it again.
- Serves the existing Script Studio at **http://192.168.4.1**.
- Uses **microSD first** and **LittleFS internal-flash fallback** when SD is absent.
- Serves the website directly from firmware if `/www` isn't on the filesystem.
- Saves scripts to `/scripts/` on the active filesystem.
- Allows you to select a saved and validated script; selection survives power loss.
- **Never runs remotely or on USB connection.** Hold BOOT >= 1.2 s and release
  to run the selected script on your **own authorized test PC**, in Notepad.
- Another BOOT press during execution issues STOP and releases all held keys.

## Initial flash/storage note

**LittleFS.begin(true)** initializes the data partition when needed; this
may format any pre-existing contents of the firmware's `spiffs` data partition
on first setup. It does **not** erase the firmware or NVS. Back up data first
if you previously used SPIFFS/LittleFS on this board.

## Build on Windows

```powershell
cd C:\Users\gabri\Projects\kUSB
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e kusb_hw06
```

## Flash

Put the board in ESP32 ROM download mode (hold BOOT, tap RESET, release BOOT),
then find the correct port:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" device list
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e kusb_hw06 -t upload --upload-port COM5
```

Replace COM5 with the displayed port. USB CDC remains disabled in this test build,
so its normal application may not present a serial COM port. The OLED is the status.

## Test steps

1. Disconnect/reconnect USB while BOOT is not held; do not open PowerShell as
   the focus window for a keyboard injection test.
2. OLED shows SSID, password, and **192.168.4.1** for 30 seconds.
3. Join the board's Wi-Fi from laptop or phone; "no Internet" is expected.
4. Open `http://192.168.4.1` (HTTP, not HTTPS) in a browser.
5. Script Studio should load **even without a microSD**, showing `FLASH` storage.
6. Save a safe test script, e.g.:

   ```duck
   REM HW06 physical opt-in smoke
   LAYOUT CH
   STRINGLN kUSB HW06 ready
   ```

7. In Device Library, **load the saved script**, then click **Select for physical run**.
8. Restart the device and confirm it starts `DISARMED`, with selection preserved.
9. Focus an empty Notepad window on your own Windows PC. Hold BOOT >=1.2s and
   release; the selected text should appear. Never test in PowerShell.
10. Disconnect USB immediately if unexpected keyboard behavior occurs.

## Notes

- This is a private local AP, **not connected to the Internet**.
- The AP passphrase is displayed physically; it is **not** exposed in HTTP status.
- Script selection is saved, but safety state is not. There is **no autorun**.
- Browser actions cannot ARM or RUN a script.
- During a run, save/rename/delete/selection endpoints require DISARMED state.
- The compiled-in website is a fallback; edit `sdcard/www/` and rebuild to update it.
- If a physical microSD is available at startup, it takes precedence over LittleFS.
  The selected filename only runs if that file exists on the active medium.
- The full embedded `web_assets.cpp` is generated; do not edit it manually.
- This patch was reviewed for syntax and source consistency here, but **full
  PlatformIO build and physical test must be done on your Windows machine**.
