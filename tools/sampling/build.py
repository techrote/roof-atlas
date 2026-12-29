"""Build an offline synchronized comparison from the pinned CYD renderer."""
import argparse
import base64
import io
import json
import os
from pathlib import Path
import subprocess as sp
import tempfile
import zipfile

from PIL import Image

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
SOURCE="a46d331be4f101d6c175239f2b968ba764c21b15"
KEYS=("half","edge","weave","stagger","native","temporal")
SIZE=(320,240)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--compiler",default="clang++")
    p.add_argument("--output",type=Path,default=ROOT/"build"/"sampling")
    args=p.parse_args()
    out=args.output.resolve()
    out.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        tree=Path(tmp)
        files=sp.check_output(["git","archive","--format=zip",SOURCE,"src","include"],cwd=ROOT)
        with zipfile.ZipFile(io.BytesIO(files)) as z:
            z.extractall(tree)
        sp.run(["git","apply","--ignore-space-change",str(HERE/"stagger.patch")],check=True,cwd=tree)
        cmd=[args.compiler,"-std=c++17","-O2","-UNDEBUG","-ffp-contract=off",
             "-DATLAS_HANDHELD=1","-Iinclude","-I"+str(ROOT/"include"/"sampling"),str(HERE/"capture.cpp"),
             "src/render.cpp","src/world.cpp","src/app.cpp","src/art.cpp","-o","sample.exe"]
        if os.name!="nt":
            cmd.append("-pthread")
        sp.run(cmd,cwd=tree,check=True)
        sp.run([str(tree/"sample.exe"),"scene.raw"],check=True,cwd=tree)
        data={name:[] for name in KEYS}
        with (tree/"scene.raw").open("rb") as f:
            for i in range(48):
                for name in KEYS:
                    raw=f.read(320*240*2)
                    # Expand RGB565 once for the browser. No resizing or filters.
                    im=Image.frombytes("RGB",SIZE,raw,"raw","BGR;16")
                    b=io.BytesIO()
                    im.save(b,format="PNG",compress_level=3)
                    if i in (13,30):
                        (out/f"{name}-{i}.png").write_bytes(b.getvalue())
                    data[name].append("data:image/png;base64,"+base64.b64encode(b.getvalue()).decode("ascii"))
            assert not f.read(1)
        html=(HERE/"viewer.html").read_text(encoding="utf8")
        assert html.count("__FRAMES__")==1
        (out/"Sampling-Room.html").write_text(html.replace("__FRAMES__",json.dumps(data,separators=(",",":"))),encoding="utf8",newline="\n")

if __name__=="__main__":
    main()
