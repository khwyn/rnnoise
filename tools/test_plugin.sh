#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
[ -f build-plugin/model.c ] || { echo 'First run tools/build_plugin.py to generate the verified model source.' >&2; exit 1; }
cc -O2 -DUSE_WEIGHTS_FILE -Iinclude -Iplugin -Isrc tests/plugin_test.c plugin/rnnoise_vst.c plugin/rnnoise_data.c build-plugin/model.c src/denoise.c src/rnn.c src/pitch.c src/kiss_fft.c src/celt_lpc.c src/nnet.c src/nnet_default.c src/parse_lpcnet_weights.c src/rnnoise_tables.c -lm -o build-plugin/plugin_test
build-plugin/plugin_test
