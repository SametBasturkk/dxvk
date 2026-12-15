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
for label in off on hybrid aggressive; do
  mode=1; strip=0
  case "$label" in off) mode=0;; hybrid) strip=1;; aggressive) strip=2;; esac
  mkdir -p "results/$label"
  NEUROVRAM="$mode" NEUROVRAM_MIP_STRIP="$strip" DXVK_LOG_PATH="$PWD/results/$label" wine ./benchmark.exe "${2:-128}" | tee "results/$label.json"
done
python3 - <<'PY'
import json
labels=('off','on','hybrid','aggressive')
rows=[json.load(open('results/'+x+'.json')) for x in labels]
base=rows[0]['local_after']-rows[0]['local_before']
print('mode         payload MiB   DXGI delta MiB   saving %   upload ms   sampling ms')
for label,r in zip(labels,rows):
 d=r['local_after']-r['local_before']
 print(f"{label:12} {r['payload_bytes']/2**20:11.2f} {d/2**20:16.2f} {100*(1-d/base) if base else 0:10.2f} {r['upload_ms']:11.2f} {r['sampling_pass_ms']:13.3f}")
if not rows[1]['converted']: raise SystemExit('No adaptive conversion observed')
if not rows[3]['payload_bytes'] < rows[2]['payload_bytes'] < rows[1]['payload_bytes']: raise SystemExit('Mip stripping savings not observed')
PY
