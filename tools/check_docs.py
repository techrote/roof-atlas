"""Local links and native-image integrity. No network requests."""
import hashlib
import json
from pathlib import Path
import re
from urllib.parse import unquote

root=Path(__file__).resolve().parents[1]
gallery=root/'docs/gallery'
for p in [root/'README.md',*(root/'docs').rglob('*.md')]:
    for link in re.findall(r'\]\(([^)]+)\)',p.read_text(encoding='utf8')):
        if link.startswith(('https://','http://','#')):
            continue
        target=(p.parent/unquote(link.split('#')[0])).resolve()
        assert root in target.parents and target.exists(),(p,link)
manifest=json.loads((gallery/'manifest.json').read_bytes())
assert len(manifest)==57
assert {p.name for p in gallery.glob('*.png')}=={r['file'] for r in manifest}
for record in manifest:
    data=(gallery/record['file']).read_bytes()
    assert data.startswith(bytes.fromhex('89504e470d0a1a0a'))
    assert hashlib.sha256(data).hexdigest()==record['sha256']
    assert record['contacts']=='0' and record['divisor']=='1'
assert (gallery/'walk.gif').read_bytes().startswith(b'GIF')
print('Local Markdown links, movie and 57 stills verified')
