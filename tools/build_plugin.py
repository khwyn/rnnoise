#!/usr/bin/env python3
"""Build the 64-bit Windows plugin with zig cc; supply a verified weights blob."""
import hashlib, pathlib, subprocess, sys
root = pathlib.Path(__file__).resolve().parent.parent
if len(sys.argv) != 3:
    sys.exit('usage: python tools/build_plugin.py /path/to/weights.bin /path/to/zig')
blob = pathlib.Path(sys.argv[1]).read_bytes()
if hashlib.sha256(blob).hexdigest() != '1ad07b428be34c74d9678d05b3c387b73ccf0e6203a1a5f9ce58689b30b303c8':
    sys.exit('wrong model SHA-256')
build = root / 'build-plugin'; build.mkdir(exist_ok=True)
model = build / 'model.c'
with model.open('w') as f:
    f.write('_Alignas(16) const unsigned char rn_model[] = {\n')
    for i in range(0,len(blob),32):
        f.write(','.join(map(str,blob[i:i+32]))+',\n')
    f.write('};\nconst unsigned int rn_model_len = sizeof(rn_model);\n')
sources = ['denoise','rnn','pitch','kiss_fft','celt_lpc','nnet','nnet_default','parse_lpcnet_weights','rnnoise_tables']
cmd = [sys.argv[2], 'cc', '-target','x86_64-windows-gnu','-O2','-shared','-DUSE_WEIGHTS_FILE','-I'+str(root/'include'),'-I'+str(root/'plugin'),'-I'+str(root/'src')]
cmd += [str(root/'src'/ (s+'.c')) for s in sources]
cmd += [str(root/'plugin/rnnoise_data.c'),str(root/'plugin/rnnoise_vst.c'),str(model),'-o',str(root/'deliverables/rnnoise_apo_x64.dll'),'-luser32']
subprocess.run(cmd,check=True)

# Zig may emit linker sidecars; they are not required by the host.
for name in ('denoise.lib', 'rnnoise_apo_x64.pdb'):
    (root / 'deliverables' / name).unlink(missing_ok=True)
