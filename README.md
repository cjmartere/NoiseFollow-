# NoiseFollow

A noise layer that follows your bass. NoiseFollow reads the volume envelope of the incoming sound, either the track it sits on or a sidechain, and uses it to drive the level and filter of a noise generator. Whatever wobble, LFO, or rhythm the bass has, the noise moves the same way.

## Controls
- **Noise type:** White, Pink, Brown, Crackle, Digital (bit-crushed/sample-held), Vinyl
- **Sidechain:** OFF follows the track's own audio. ON follows the sidechain input. In Ableton, set it from the plugin's sidechain dropdown.
- **Follower:** Attack/Release (how tightly the noise tracks), Sens (input gain into the follower), Gate (ignores quiet bleed), Depth (0 = constant noise, 1 = fully follows)
- **Filter:** Cutoff, Flt Follow (envelope opens the low-pass, like an LFO on the filter), Reso, Low Cut (keeps the noise out of your sub)
- **Output:** Noise level, Dry level (set to -60 for noise only), Width (mono to stereo noise)

## Build
Requires CMake 3.22+ and Xcode (Mac) or Visual Studio 2022 (Windows).
```
git clone --depth 1 --branch 8.0.4 https://github.com/juce-framework/JUCE.git JUCE
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
Output: `build/NoiseFollow_artefacts/Release/VST3/NoiseFollow.vst3`
Copy it to `/Library/Audio/Plug-Ins/VST3` (Mac) or `C:\Program Files\Common Files\VST3` (Windows), then rescan in Ableton.

No compiler? Push this folder to a GitHub repo. The included GitHub Actions workflow builds Mac (VST3 + AU, universal) and Windows (VST3). Download the files from the run's Artifacts.
