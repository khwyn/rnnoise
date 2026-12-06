# RNNoise for Equalizer APO: research, setup and validation

## What this is

`deliverables/rnnoise_apo_x64.dll` is an experimental 64-bit **VST2-compatible** effect containing this checkout's RNNoise inference engine and the regular model. It is for speech noise suppression, not general music restoration, echo cancellation, microphone gain or equalization. It has no configurable gate, mix or threshold. Speech can be distorted or quiet syllables suppressed; compare recordings before and after.

The ordinary RNNoise C library DLL is not an Equalizer APO VST plugin. The Equalizer APO source mirror's [`VSTPluginLibrary.cpp`](https://github.com/mirror/equalizerapo/blob/53d885f7f1a097b457e17a5206b7d60f647877a8/helpers/VSTPluginLibrary.cpp) looks up `VSTPluginMain`; [`VSTPluginInstance.cpp`](https://github.com/mirror/equalizerapo/blob/53d885f7f1a097b457e17a5206b7d60f647877a8/helpers/VSTPluginInstance.cpp) uses the VST 2.x ABI and overwrites `AEffect::user`. The adapter stores its state in `object` instead. The cited mirror revision predates the 1.4.2 release, so this is source-based compatibility, not proof of a Windows test. Stock Equalizer APO supports VST2; VST3 support in community forks is a separate project. [Official release notes](https://sourceforge.net/projects/equalizerapo/files/) state that plugin architecture must match the OS.

## Installation (Windows x64)

1. Back up `C:\Program Files\EqualizerAPO\config\config.txt` before changing anything. Install Equalizer APO for the intended **capture** device using its Device Selector. Restart if requested. Enable audio enhancements on the microphone if Windows exposes that option.
2. Set the microphone's Windows recording format to **48,000 Hz** in Sound settings / recording device properties / Advanced. Apps and drivers can affect the actual APO processing rate. At any other rate this plugin passes the input through unchanged, without noise suppression; it does not resample or warn audibly.
3. Copy `rnnoise_apo_x64.dll` and `RNNOISE-LICENSE.txt` into `C:\Program Files\EqualizerAPO\VSTPlugins\`. Ensure the Windows audio service can read the files.
4. In Configuration Editor, scope the configuration to the microphone using **Control > Device**, then add **Plugins > VST plugin** and select the DLL. Save. Alternatively, below a Device line that uniquely matches the microphone, add:

   ```text
   VSTPlugin: Library rnnoise_apo_x64.dll
   ```

   Relative paths are resolved from `VSTPlugins`. The [official configuration reference](https://sourceforge.net/p/equalizerapo/wiki/Configuration%20reference/) describes device scoping: subsequent lines apply only to matching devices until another Device line. Avoid applying this speech effect to speakers or music unintentionally.
5. Record samples with and without the plugin, using the same microphone and noise conditions. Avoid stacking multiple suppressors. If audio is missing or distorted, remove/disable the VST line and restore your backup. Some exclusive-mode audio paths bypass Equalizer APO. The DLL may remain locked by the audio service; restart the service or Windows before replacing it.

## Engineering choices and limitations

- One mono input/output, independent state per instance. The inspected Equalizer APO source creates enough instances to cover selected channels. Mono avoids combining channels; multichannel uses more CPU and has not been validated on Windows.
- RNNoise consumes 480 samples per 10 ms at 48 kHz, in 16-bit PCM amplitude units represented as floats. The adapter scales normalized VST floats, buffers arbitrary host block sizes and accepts in-place buffers. It clips inputs outside ±1, and replaces non-finite input with zero to avoid contaminating recurrent state.
- The frame queue adds 480 samples; this RNNoise revision has a 20 ms analysis/lookahead path, for a nominal total **1,440 samples / 30 ms**. The adapter reports that value at 48 kHz and zero in unsupported-rate bypass. The inspected Equalizer APO filter does not explicitly compensate `initialDelay`. This latency is unsuitable for some live monitoring.
- No allocation, file access, locks or logging in the process callback. The regular model is embedded, so no external model file or internet is needed at runtime. The conservative baseline x64 build does not require AVX2, but may use more CPU than an optimized runtime-dispatched build. CPU usage has not been measured on target hardware.
- No denoising-quality claim is made against the original algorithm: the improvement is the integration, per-channel state, frame handling, input sanitization and packaging. There is no independent listening benchmark, objective speech-quality measurement, Windows/Wine execution, or real Equalizer APO test yet. A PE export/import inspection and native host/DSP tests are not substitutes for testing on your own Windows device.
- Prior art: [werman/noise-suppression-for-voice](https://github.com/werman/noise-suppression-for-voice) offers more mature controls, recommends 48 kHz, and documents speech-loss tradeoffs and 30 ms baseline latency. Its processing and model choices differ; this DLL is not based on its plugin code.

## Model provenance and reproducible build

The checked-out upstream code is xiph/rnnoise revision `70f1d256acd4b34a572f999a05c87bf00b67730d`. The repository's `model_version` names archive SHA-256 `0a8755f8e2d834eff6a54714ecc7d75f9932e845df35f8b59bc52a7cfe6e8b37`. That archive was unreachable in the build environment. The embedded binary weights were obtained from [Cap's vendored RNNoise](https://github.com/CapSoftware/Cap/tree/09adf1f3f8/crates/rnnoise), which documents the same upstream revision and archive and states that its `weights.bin` was produced with upstream's `dump_weights_blob`. The binary's SHA-256 was independently checked as `1ad07b428be34c74d9678d05b3c387b73ccf0e6203a1a5f9ce58689b30b303c8`; this verifies the copy against Cap's documented digest, **not** against the inaccessible original archive. `plugin/rnnoise_data.c` and `.h` are the matching generated initializer and header from that source. RNNoise's BSD license accompanies the binary. The adapter declares the necessary ABI itself and does not include Steinberg's SDK; VST is a Steinberg trademark. Verify any distribution/licensing requirements separately.

With Python 3, Zig and the above weights file:

```sh
python3 tools/build_plugin.py /path/to/weights.bin /path/to/zig
./tools/test_plugin.sh
```

The build verifies the blob hash, generates a temporary C representation in ignored `build-plugin/`, and outputs the Windows DLL in `deliverables/`. Native tests compare streamed plugin output with direct RNNoise calls, check irregular block partitioning, reset, unsupported-rate bypass, and non-finite input. They require a native C compiler. The Windows binary uses Windows UCRT and User32/Kernel32; its architecture, exports and imports can be inspected using `objdump -p` or a PE viewer.
