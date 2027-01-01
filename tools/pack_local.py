"""Make a local-only Hybrid kit with the user's sector assets. Never stage it."""
import os
import subprocess
from pathlib import Path
from pack_firmware import ROOT, assemble, require, verify, sha
from pack_handheld import archive, check_stamp, checksum, NOTICES, verify as verify_kit

rev = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip()
packages = Path(os.getenv('PLATFORMIO_PACKAGES_DIR', Path(os.getenv(
    'PLATFORMIO_CORE_DIR', Path.home() / '.platformio')) / 'packages'))
selector = (packages / 'framework-arduinoespressif32/tools/partitions/boot_app0.bin').read_bytes()
full, app = assemble(ROOT / '.pio/build/sector', 'hybrid', selector)
verify(full, app, 'hybrid')
check_stamp(app, rev)
require(b'local-map\0' in app, 'Missing private walk')
local = ROOT / 'build/map41'
files = {'roof-atlas-hybrid-APP.bin': app, 'roof-atlas-hybrid-FULL-4MB.bin': full,
         'CYD-010.md': (ROOT / 'docs/CYD-010.md').read_bytes(),
         'LOCAL.txt': (f'Private Hybrid walk. Keep this kit local.\nSource {rev}\n'
                       f'Imported data SHA-256 {sha((local / "sector_data.h").read_bytes())}\n'
                       'Hold LEVEL, choose LOCAL MAP. Tap to use. Hold still, then release to leave.\n'
                       'The full 4 MB image erases all saved progress.\n').encode('ascii')}
for name in NOTICES:
    files['notices/' + name] = (ROOT / 'docs/notices' / name).read_bytes()
files['SHA256SUMS.txt'] = ''.join(
    f'{sha(data)}  {name}\n' for name, data in sorted(files.items())).encode('ascii')
path = local / 'roof-atlas-local-hybrid.zip'
sums = path.with_suffix('.zip.sha256')
path.write_bytes(archive(files))
sums.write_bytes(checksum(path))
verify_kit(path, sums, files)
print('Verified local Hybrid', rev, len(app), sha(app))
