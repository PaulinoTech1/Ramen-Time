"""Offline Vulkan game shaders. No runtime shader source compilation."""
import argparse
import pathlib
import struct
import subprocess

p = argparse.ArgumentParser()
p.add_argument('--glslc', required=True, type=pathlib.Path)
p.add_argument('--out', required=True, type=pathlib.Path)
a = p.parse_args()
root = pathlib.Path(__file__).resolve().parent.parent
a.out.mkdir(parents=True, exist_ok=True)
text = '#pragma once\n#include <cstdint>\n'
for stage in ('vert', 'frag'):
    output = a.out / ('game.' + stage + '.spv')
    subprocess.run([str(a.glslc), '--target-env=vulkan1.1', str(root / ('app/src/main/cpp/game.' + stage)), '-o', str(output)], check=True)
    validator = a.glslc.with_name('spirv-val.exe' if a.glslc.suffix == '.exe' else 'spirv-val')
    subprocess.run([str(validator), '--target-env', 'vulkan1.1', str(output)], check=True)
    raw = output.read_bytes()
    words = struct.unpack('<' + 'I' * (len(raw)//4), raw)
    text += 'static constexpr uint32_t game_' + stage + '[]={' + ','.join(hex(w) for w in words) + '};\n'
(a.out / 'game_spv.h').write_text(text, encoding='utf-8')
