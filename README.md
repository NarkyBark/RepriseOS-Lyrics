# Lyrics 0.4.0 for RepriseOS

Version 0.4.0 by HonkyKong

Unofficial RepriseOS port of Lyrics 0.3.3 by 0xAu, ported from 0.3.1

Modified 2026-12-12. GPL-3.0-only.
https://github.com/aurelian-th/ipod-things/tree/d6ef4e41c2c008ff990f68e2c8e536ca7549e2b1/source/firmware/extensions/lyrics

Updated main.c, manifest, Makefile and English menu labels for RepriseOS SDK 2.6. Always show Lyrics in Now Playing and Music. Original parsers and tests retained. Host tests and package checks passed. Hardware untested.

Use Python 3.11+, make and Arm GNU Toolchain 14.2.Rel1 with arm-none-eabi-gcc on PATH. From this directory with the included SDK:

    make SDK="$PWD/../rvx-sdk" CROSS_COMPILE=arm-none-eabi- all
    python3 tests/run.py ../rvx-sdk

Output is build/lyrics.rvx. SDK from https://github.com/RepriseOS/repriseos/tree/391b8648ce6c40a2819becf450cd91889aa7fd72/rvx-sdk
