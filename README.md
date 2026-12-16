![S5 Unlocker v3.0](s5_unlocker_v30_hero_3e811465.png)

**[Leave a tip ↗](https://buy.stripe.com/5kQ7sMebI3HNfgSfFxgjC00)** · **[Open in Chrome (v3.0)](https://rileydeacon.github.io/s5-unlocker/)** · **[Plugins & SDK](https://rileydeacon.github.io/s5-unlocker/#customize)** · **[Troubleshooting & FAQ](https://rileydeacon.github.io/s5-unlocker/#help)**

**S5 Unlocker** is a free, open-source WebUSB tool that unlocks hidden modes and features on the **original Panasonic Lumix DC-S5 and DC-S5D (Firmware 2.9)**.

Key features include **6K Open Gate**, **3K Open Gate (24p / 25p / 48p / 50p / 60p)**, **Full-Width CinemaScope**, **0% NR & Sharpening**, **1.65x & 1.25x Anamorphic De-Squeeze**, **400M ALL-I**, and **unlimited recording**.

> *S5 Unlocker is an unofficial open-source tool, not affiliated with, sponsored, or endorsed by Panasonic. It supports only the original Lumix DC-S5 and DC-S5D on Firmware 2.9 and is provided as-is under the [MIT License](LICENSE) — use at your own risk.*

## How it Connects
S5 Unlocker connects to the camera via USB-C in Chrome or Edge on a Mac, Windows, Linux or Android device. **S5 Unlocker also works offline.** Download the provided HTML file and run it on any compatible device's Chrome or Edge browser without an internet connection.

## Install Modes
**Temporary Mode** works only in temporary RAM and will disappear upon battery removal, battery depletion or after long periods of time powered off.

**Always On Mode** installs a small helper in empty flash memory so your modes automatically re-apply after a cold boot. You can remove it using S5 Unlocker at any time.

## Feature List

| Feature | Details |
| --- | --- |
| **6K Open Gate**<br>*Full Sensor 3:2, 10-bit 4:2:0 HEVC* | Record in full 6K resolution or downsample in-camera before HEVC compression to 4.6K, 4.2K, 3.84K or 2.88K. Record at 23.98p, 24.00p or 25.00p with selectable HEVC bitrates of 200M, 150M, 100M or 72M. |
| **3K Open Gate @ 24p–60p**<br>*Full Sensor 3:2, 10-bit 4:2:0 HEVC* | Record the full sensor via 2x2 pixel binning (~2x faster rolling shutter) at 24.00p, 48.00p & 59.94p (NTSC) or 25.00p & 50.00p (PAL) with selectable bitrates (200M, 150M, 100M or 72M). |
| **Unlimited Recording Time in All Modes** | Removes Panasonic's fixed 30-minute recording timer across every mode (thermal protection still applies). |
| **0% Noise Reduction & Sharpening**<br>*V-Log + Global 3D NR* | Turn off hidden V-Log noise reduction & sharpening (at `0` = completely off; raise to `+0.5..+10` anytime for stock) and hardware 3D temporal NR globally for a more organic, film-like texture. |
| **6K CinemaScope**<br>*Full Width 2.4:1, 10-bit 4:2:0 HEVC* | Record in widescreen (6K, 4K, 3.8K or 2.88K) and downsample in-camera before HEVC compression at 23.98p, 24.00p or 25.00p with selectable bitrates and native 2.4:1 live-view letterboxing. |
| **4K CinemaScope High-FPS**<br>*Full Width 2.4:1, 10-bit 4:2:0 HEVC* | Record in high-FPS widescreen at 48.00p (NTSC, 4096×1664) or 50.00p (PAL, 3840×1664) with selectable bitrates and native 2.4:1 live-view letterboxing. |
| **1.65x & 1.25x Anamorphic De-Squeeze**<br>*In-Camera Live View Display* | Unlocks Panasonic's built-in **1.65x** and **1.25x** anamorphic display de-squeeze options alongside the stock ratios (enabled automatically). |
| **10-bit 4:2:2 1080p S&Q Slow-Motion**<br>*NTSC Only* | Upgrades all 1080p 23.98p S&Q modes to 10-bit 4:2:2.<br>*Note: the menu badge will still show 8-bit 4:2:0.* |
| **ALL-I Recording**<br>*NTSC Only* | Record All-Intra C4K, 4K UHD, 4K 4:3 Anamorphic (400M) and 1080p (200M) at 24.00p, 23.98p, 29.97p and 59.94p. 400M options require V60/V90 cards for sustained recording. |
| **Additional Features** | • True 24.00p C4K, 4K UHD & 4K Anamorphic 4:3 (150M 10-bit 4:2:2, NTSC)<br>• Super35 4K UHD 48.00p (APS-C, 200M/150M/100M/72M 10-bit 4:2:0 HEVC)<br>• Force HDMI Output to 1080p |

> *Note that in PAL, CinemaScope 50p uses the `4K 50p` slot and CinemaScope 25p uses the `5.9K 25p` slot in the Rec Quality menu.*

## S5 Plugins & Open SDK
Starting with **S5 Unlocker v2.5+ (Always On Mode)**, you can load optional add-on tools directly from your SD card with no USB cable or camera reflash required. Official plugins run strictly in temporary RAM and are 100% reversible by removing the files from your SD card.

* **Live Synchro Scan (`SYNCHRO.S5P`):** Fine-tune shutter speed in **±0.1 Hz** steps right inside `ANGLE/ISO` mode (keeping proper ISO values on screen), with automatic frame-rate detection (including True 24p Open Gate and True 48p), clean EVF/LCD positioning, and automatic locking during recording. Adjust in standby after a brief pause when exiting menus or stopping recording.
* **Gyroflow Stabilization (`GYROFLOW.S5P`)** saves up to 30 minutes of motion data per clip without limiting video recording time. The [updated plugin pack](https://rileydeacon.github.io/s5-unlocker/downloads/) fixes sidecar naming in folders with renamed clips and protects existing logs. If a matching `.gcsv` is missing, check `S5PLUG` for `GYRO_####.gcsv`.
  * New logs default to `Zxy`. To keep `XYZ`, set `orient_idx=0` in `S5PLUG/GYROFLOW.TXT` and follow the plugin restart steps. Existing logs are unchanged.
  * Already using the 3.0 pack? Replace only `S5PLUG/S5UCORE.BIN` and `S5PLUG/GYROFLOW.S5P` from the updated pack and follow the restart steps. Your plugin list stays intact.
* **1-Tap False Color (`FALSECLR.S5P`):** Turns your V-Log View Assist Fn button into an instant LCD toggle between Rec.709 and calibrated V-Log False Color (HDMI and Playback stay completely clean).
* **ARIA Log (`ARIA.S5P`)** replaces V-Log in recorded clips for grading with LUTs designed for ARRI LogC3. To restore stock V-Log, change `ARIA.S5P` to `#ARIA.S5P` in `S5PLUG/LIST.TXT` and restart as described in the guide.
* **Open Plugin SDK (API v1.1):** Build and share your own `.S5P` plugins in C with access to lifecycle hooks, synchronous LCD overlays, 500 Hz IMU telemetry, lens/exposure/health/audio readouts, Synchro Scan, and Dual Native ISO control.

**[Download S5 Plugins v3.0 & Read the Guide](https://rileydeacon.github.io/s5-unlocker/downloads/)** · **[Browse Plugin SDK & Examples](sdk/)**

## Shooting Tips & Unlock Quirks
* Not all mode icons update to reflect the true recording format—this is a known and accepted quirk. Go to **Menu → Video → Rec Quality** and read the text detail under each mode to confirm your recording mode.
* When recording in lower custom bit rates the remaining time counter still estimates 200M but will tick down proportionally slower as you film, relative to your chosen bit rate.
* Any modes above 200M will require V60 or V90 cards for sustained recording.

> **Note:** If you are using temporary install mode and leave the camera set to an unlocked mode (e.g., 6K Open Gate) when removing the battery, you may see an empty Rec Quality screen after the cold boot. If this happens, enter live view, press Q and select a new Rec Quality mode via the touch screen. If that does not work, use the Reset Rec Settings in the Setup menu.

### Rolling Shutter Speeds

| Mode                                   |          Readout |
| -------------------------------------- | ---------------: |
| **Open Gate 23.98p**                   |      **30.9 ms** |
| **Open Gate True 24.00p / PAL 25p**    |      **26.5 ms** |
| **3K Open Gate 24.00p / 25.00p (PAL)** |     **~15.5 ms** |
| **3K Open Gate 48.00p**                |      **14.8 ms** |
| **3K Open Gate 50.00p (PAL)**          |      **12.8 ms** |
| **3K Open Gate 59.94p**                |      **12.4 ms** |
| **CinemaScope 23.98p / 24.00p / 25p**  | **14.9–15.0 ms** |
| **CinemaScope High-FPS** *(48p / 50p)* | **15.0–15.5 ms** |

### BMCC 6K Matching LUTs
John Druzbik ([johndruzbik.com](https://johndruzbik.com/blog/five-camera-color-matrix-remapping/)) created a free set of BMCC 6K matching LUTs for use when matching the S5 to the BMCC 6K. Visit his website to view the comparisons and read about the LUT creation process.

## Credits & Links

An independent open-source project by [Riley Deacon](https://rileydeacon.com). Special thanks to **John Druzbik** ([johndruzbik.com](https://johndruzbik.com)) for contributing to 0% NR & Sharpening and **Shueib Dahir** for PAL testing.

[Open in Chrome (v3.0)](https://rileydeacon.github.io/s5-unlocker/) · [Plugins & SDK](https://rileydeacon.github.io/s5-unlocker/#customize) · [Troubleshooting & FAQ](https://rileydeacon.github.io/s5-unlocker/#help) · [Report an issue](https://github.com/rileydeacon/s5-unlocker/issues) · [Buy me a coffee](https://buy.stripe.com/5kQ7sMebI3HNfgSfFxgjC00)
