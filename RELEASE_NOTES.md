### New in v1.5.2
- **Limiter true peak:** the output limiter ceiling is now -1.5 dBFS (was -1.0). With very hot input on drum loops the true peak used to reach +0.05 dBTP between the samples; now it stays below -0.4 dBTP

### New in v1.5.1
- **Fix:** NaN or Inf at the input no longer poisons the plug-in permanently (it was silent until a restart or Erase). Such samples are now treated as silence

### New in v1.5.0
- **Themes**: three-line button top right with Init, Light Gray, Dark and Colorblind, like the other plugins. Init is the original look. The theme is saved with the project
- Colorblind uses the Okabe-Ito colours, so the four algorithms, record and the limiter light stay apart for every kind of colour blindness
- Manuals (EN and DE) updated

### New in v1.1.0
- **Cleaner tape at any speed**: with the tempo fader away from 0, the tape path is now much cleaner. Reading and writing use cubic (Hermite) interpolation instead of linear and hold, so the mirror frequencies and the grit drop by 20 to 30 dB (for example at -8 %: 4 kHz from -17 to -49 dB)
- At speed 0 (centre) nothing changes: the sound and the loop lengths are exactly as before
- Test suite repaired and extended (new resampling test)

### New in v1.0.0
- **Tempo fader** next to the disc, like the pitch fader of a Technics SL-1200: the delays play slower (up) or faster (down) and the pitch follows, like tape. Centre detent with a lit bar, double-click resets, mouse wheel for fine steps
- **Range switch**: 8 %, 16 % or TAPE (-50 % to +100 %, one octave down or up)
- **Tape trick**: slow down, record, go back to 0, and the recording sounds higher and faster. Layer overdubs at different pitches
- **Half Speed** is gone, the fader covers it (TAPE, -50 %)
- Window is wider (1000 x 516) to make room for the fader
- Manuals (EN and DE) and screenshot updated

### New in v0.3.6
- Manuals (EN and DE) updated: new screenshot with the orange frame

### New in v0.3.5
- **Frame**: the window now has the same 4 px orange frame as Gain, Dub Delay and Remember, so all plugins share one look

### New in v0.3.4
- **Manuals**: new PDF manuals in English and German, attached to this release (also linked on the download page)
- Manual covers quick start, every control, recipes and install

## Drift Station v0.3.3

- **CLAP format** (Bitwig, Reaper ...) in addition to VST3 and Audio Unit. The installer puts it in /Library/Audio/Plug-Ins/CLAP.

- **Opens at 100 %**: the window always opens at its normal size, like One Shooter, Quad Shooter and Repetitor. You can still drag the bottom right corner (70 % to 200 %).

### v0.3.1

- **Uninstaller**: `DriftStation-Uninstaller.pkg` removes Drift Station with a double-click (VST3, Audio Unit, Standalone app). Your projects stay untouched.

### v0.3.0

- **Steady pitch in the delays**: Drift now moves every delay line only on its own side of the stereo field. Before, copies of the same tone could cross and briefly waver in pitch (up to about 40 cents in 4 Delays with high Drift). Now it stays below 1 cent, so drones are rock solid for playing over them.
- **Stereo sway**: the memory output slowly drifts between left and right in the background, like the hardware. Your live input stays in the centre.
- **Resizable window**: drag the bottom right corner (70 % to 200 %).
- **Mix** moved to the far right and highlighted, Limit renamed to **Limiter**

From v0.2.0: input auto gain, Transpose (-24 to +12 st), Limiter with gain-reduction light, "by Dani Koenig" header.

**Install:** download `DriftStation-Installer.pkg` and follow `INSTALL.txt` (Apple Silicon, macOS 11+).
