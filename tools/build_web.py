"""Build an offline single-file explorer with an activated Emscripten SDK."""

import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / 'build' / 'web'
OUT = ROOT / 'dist' / 'web'
BUILD.mkdir(parents=True, exist_ok=True)
OUT.mkdir(parents=True, exist_ok=True)
em = shutil.which('em++') or shutil.which('em++.bat')
if not em:
    raise SystemExit('Activate Emscripten before running build_web.py')
files = ['src/app.cpp', 'src/world.cpp', 'src/render.cpp', 'src/art.cpp', 'web/bridge.cpp']
subprocess.run([em, '-std=c++17', '-Iinclude', '-O3', '-ffp-contract=off',
                *files, '--no-entry', '-sSINGLE_FILE=1', '-sENVIRONMENT=web',
                '-sFILESYSTEM=0', '-sMODULARIZE=1', '-sEXPORT_NAME=AtlasCore',
                '-sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAPU16,UTF8ToString',
                '-sINITIAL_MEMORY=4194304', '-sSTACK_SIZE=262144',
                '-o', str(BUILD / 'explorer.js')], check=True, cwd=ROOT)
html = (ROOT / 'web/index.html').read_text(encoding='utf8')
js = (BUILD / 'explorer.js').read_text(encoding='utf8')
assert html.count('<!--engine-->') == 1
page = html.replace('<!--engine-->', '<script>' + js + '</script>')
(OUT / 'index.html').write_bytes(page.encode())
shutil.copyfile(ROOT / 'web/concept.html', OUT / 'concept.html')
print('Ready:', OUT / 'index.html')
