import base64,io,json
from pathlib import Path
from PIL import Image
import numpy as np
p=Path("build/sampling/Sampling-Room.html").read_text(encoding='utf8')
d=json.loads(p.split('<script type="application/json" id="data">')[1].split('</script>')[0])
def load(k):
 return np.stack([np.asarray(Image.open(io.BytesIO(base64.b64decode(im.split(',')[1]))))[:208] for im in d[k]]).astype(np.float32)
ref=load('native');half=load('half')
def rms(v):return np.sqrt(np.mean(v*v))
for k in d:
 x=load(k);e=x-ref
 delta=np.diff(e.reshape(2,24,208,320,3),axis=1)
 print(k,'rms',round(float(rms(e)),2),'seq delta',round(float(rms(delta)),2),'abs',round(float(np.mean(abs(e))),2),'unchanged',round(float(np.all(x==half,axis=3).mean()*100),1))
