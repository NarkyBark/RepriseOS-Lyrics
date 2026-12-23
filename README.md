# Lyrics 0.4.1 for RepriseOS

Version 0.4.1 by HonkyKong

Unofficial RepriseOS port of Lyrics 0.3.3 by 0xAu, ported from 0.3.1

GPL-3.0-only.
https://github.com/aurelian-th/ipod-things/tree/d6ef4e41c2c008ff990f68e2c8e536ca7549e2b1/source/firmware/extensions/lyrics


## Install and use

Download [lyrics.rvx](https://github.com/NarkyBark/RepriseOS-Lyrics/releases/latest/download/lyrics.rvx) and copy it to `/Reprise/Extensions/` on the iPod. Eject and restart. Built with the RepriseOS v0.5.5 SDK (RVX API 2.21). Requires RVX API 2.12 or newer.

Open **Music → Lyrics** or choose **Lyrics** from the Now Playing or song context menu. Turn the wheel to scroll. Press Center to return to the current timed line.

While a song plays and the Lyrics screen shows lyrics, the viewer keeps the backlight and iPod awake. Normal timeouts resume when playback pauses or stops, the viewer is covered or closed, or no lyrics are available. This uses more battery and leaves your saved power settings unchanged.

Under **Settings → Lyrics**, choose **Font** (Helvetica or DejaVu Serif), **Font Size** (Automatic, Normal or Large) and **Color** (Theme, Blue, Green, Purple or Red). RepriseOS saves your choices. Automatic enlarges the active line when it fits. DejaVu Serif covers printable ASCII. Lines with other characters use Helvetica.

The viewer reads embedded MP4 lyrics and ID3v2 SYLT and USLT frames. For separate lyrics, put `Artist - Title.lrc` or `Title.lrc` in `/Lyrics/` at the root of the iPod.

## Build and test

Use Python 3.11+, make, and Arm GNU Toolchain 14.2.Rel1 with `arm-none-eabi-gcc` on PATH. From the extension checkout, run the following with a free sibling directory named `lyrics-sdk`.

```sh
git clone https://github.com/RepriseOS/repriseos.git ../lyrics-sdk
git -C ../lyrics-sdk checkout 04434fc6cae3ed3a83b08ced0488639c419cc27e
make SDK="$PWD/../lyrics-sdk/rvx-sdk" CROSS_COMPILE=arm-none-eabi- all
python3 tests/run.py ../lyrics-sdk/rvx-sdk
```

The build produces `build/lyrics.rvx`. The release asset is also in `dist/lyrics.rvx`. Host parser tests passed. Hardware testing is unconfirmed.

The bundled DejaVu Serif glyphs are covered by [FONT-LICENSE](FONT-LICENSE). To regenerate `serif.h`, install Pillow and DejaVu Serif and run `python3 generate_serif.py`.
