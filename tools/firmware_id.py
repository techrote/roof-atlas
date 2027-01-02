"""PlatformIO pre-script. Refresh the identity even on incremental builds."""
from pathlib import Path
import subprocess

Import("env")
root = Path(env.subst("$PROJECT_DIR"))
build = Path(env.subst("$BUILD_DIR"))
build.mkdir(parents=True, exist_ok=True)
version = "010-salt-choir-dev"


def git(*args):
    return subprocess.check_output(["git", "-C", str(root), *args], text=True).strip()


# Never borrow a parent checkout's revision in a standalone source archive.
revision = "unversioned"
if (root / ".git").exists():
    revision = git("rev-parse", "--verify", "HEAD")
    if git("status", "--porcelain", "--untracked-files=normal"):
        revision += "-dirty"
header = build / "atlas_firmware_id.h"
content = (f'#define ATLAS_FW_VERSION "{version}"\n'
           f'#define ATLAS_FW_REVISION "{revision}"\n').encode("ascii")
if env.subst('$PIOENV') == 'sector':
    from hashlib import sha256
    data = (root / 'build/map41/sector_data.h').read_bytes()
    content += f'#define ATLAS_SECTOR_DATA "{sha256(data).hexdigest()}"\n'.encode('ascii')
    art = root / 'build/map41/sector_sprites.h'
    digest = sha256(art.read_bytes()).hexdigest() if art.exists() else 'none'
    content += f'#define ATLAS_SECTOR_ART "{digest}"\n'.encode('ascii')
if not header.exists() or header.read_bytes() != content:
    header.write_bytes(content)
env.Append(CPPPATH=[str(build)])
