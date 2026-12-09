# Dirteezy Vocal Chain

An all-in-one vocal chain plugin (AU / VST3) with built-in pitch correction and a preset system.

![screenshot](docs/screenshot.png)

**Chain:** Gate → Tuner → EQ → Compressor → De-Esser → Saturation → Radio/Phone FX → Doubler → Delay (tempo-synced) → Reverb → Output

**Presets:** factory presets (Init, Late Night Toronto, Melodic Bounce, Robot Trap, After Hours, Radio Call) plus your own, saved to `Documents/Dirteezy Vocal Chain/Presets`.

## Download (Mac)

Go to **Releases → latest** and download `Dirteezy-Vocal-Chain-Mac.zip`. Install steps are in `INSTALL.txt` inside the zip (also in [docs/INSTALL-MAC.txt](docs/INSTALL-MAC.txt)).

Every push to `main` rebuilds it automatically (see the **Actions** tab).

## Building yourself

```
git clone --depth 1 --branch 8.0.4 https://github.com/juce-framework/JUCE.git JUCE
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Offline tests: configure with `-DDVC_BUILD_TESTS=ON` and run `DVCTests`.

Built with [JUCE](https://juce.com) (AGPLv3 / commercial license — get the free JUCE Starter license or keep the source public before selling it).
