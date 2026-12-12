# Lyrics 0.4.0 for RepriseOS

Version 0.4.0 by HonkyKong

Unofficial RepriseOS port of Lyrics 0.3.3 by 0xAu, ported from 0.3.1

Modified 2026-12-12. GPL-3.0-only.
https://github.com/aurelian-th/ipod-things/tree/d6ef4e41c2c008ff990f68e2c8e536ca7549e2b1/source/firmware/extensions/lyrics


## Install and use

Download [lyrics.rvx](https://github.com/NarkyBark/RepriseOS-Lyrics/releases/latest/download/lyrics.rvx) and copy it to `/Reprise/Extensions/` on the iPod. Eject and restart. This beta targets RVX API 2.6.

Open **Music → Lyrics** or choose **Lyrics** from the Now Playing or song context menu. Turn the wheel to scroll. Press Center to return to the current timed line.

The viewer reads embedded MP4 lyrics and ID3v2 SYLT and USLT frames. For separate lyrics, put `Artist - Title.lrc` or `Title.lrc` in `/Lyrics/` at the root of the iPod.

## Build and test

Use Python 3.11+, make, and Arm GNU Toolchain 14.2.Rel1 with `arm-none-eabi-gcc` on PATH. From the extension checkout, run the following with a free sibling directory named `lyrics-sdk`.

```sh
git clone https://github.com/RepriseOS/repriseos.git ../lyrics-sdk
git -C ../lyrics-sdk checkout 391b8648ce6c40a2819becf450cd91889aa7fd72
make SDK="$PWD/../lyrics-sdk/rvx-sdk" CROSS_COMPILE=arm-none-eabi- all
python3 tests/run.py ../lyrics-sdk/rvx-sdk
```

The build produces `build/lyrics.rvx`. The release asset is also in `dist/lyrics.rvx`. Host parser tests passed. Hardware testing is unconfirmed.
