#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dlls="$(realpath "${1:?Pass directory containing 64-bit d3d11.dll and dxgi.dll}")"
test -f "$dlls/d3d11.dll"
test -f "$dlls/dxgi.dll"
x86_64-w64-mingw32-g++ -O2 -std=c++17 -static main.cpp -o benchmark.exe -ld3d11 -ldxgi -ld3dcompiler
cp "$dlls/d3d11.dll" "$dlls/dxgi.dll" .
export WINEPREFIX="${WINEPREFIX:-$PWD/wine-prefix}"
export WINEDLLOVERRIDES="d3d11,dxgi=n"
export DXVK_LOG_LEVEL=info
mkdir -p results/off results/on
for mode in 0 1; do
  label=off; if [[ "$mode" == 1 ]]; then label=on; fi
  NEUROVRAM="$mode" DXVK_LOG_PATH="$PWD/results/$label" wine ./benchmark.exe "${2:-128}" | tee "results/$label.json"
done
python3 - <<'PY'
import json
a,b=[json.load(open('results/'+x+'.json')) for x in ('off','on')]
for k in ('payload_bytes','upload_ms','sampling_pass_ms'):
 print(f'{k}: {a[k]} -> {b[k]}')
print('DXGI local usage delta:',a['local_after']-a['local_before'],'->',b['local_after']-b['local_before'])
print('Converted:',b['converted'],'/',b['textures'])
if not b['converted']: raise SystemExit('No conversion observed; check DLLs and logs')
PY
