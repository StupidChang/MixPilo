"""Run with Python 3.11; only synthetic in-memory signals and anonymous pipes."""
import array
import json
import math
import subprocess
import sys
import time
from worker import PACK, ROOT, LENGTH, verify

model = ROOT / 'build/packs' / json.loads(PACK.read_text())['id'] / 'yamnet.tflite'
meta = json.loads(PACK.read_text())
data = model.read_bytes()
verify(data, meta)
for raw, cfg in [(data[:-1], meta), (data, dict(meta, schema=2)), (data,dict(meta, policy='write'))]:
    try:
        verify(raw,cfg)
    except ValueError:
        continue
    raise AssertionError('bad pack accepted')

def invoke(path, payload, timeout=15):
    try:
        proc = subprocess.run([sys.executable,'-I',str(PACK.with_name('worker.py')),str(path)],
                              input=payload, capture_output=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return []
    if proc.returncode:
        print(proc.stderr.decode(errors='replace')[-350:])
        return []
    return [json.loads(line) for line in proc.stdout.splitlines()]

tone = array.array('f', (.25*math.sin(i*2*math.pi*440/16000) for i in range(LENGTH))).tobytes()
batch = b'P'+b'A'+bytes(LENGTH*4)+(b'A'+tone)*20
t=time.perf_counter()
out=invoke(model,batch)
assert len(out)==23 and out[0]['status']=='ready' and out[1]['status']=='alive',out[:1]
assert all(r['status']=='tags' and len(r['top'])==3 for r in out[2:])
assert out[3]==out[-1]
print('21 frames incl startup: %.3f s' % (time.perf_counter()-t),out[2]['top'][0],out[3]['top'][0])
assert not invoke(model,b'Ashort')
assert not invoke(model.with_suffix('.missing'),b'P')
assert not invoke(model,b'P',.001)
print('Contract, hash, heartbeat, inference, repeat, truncation, missing pack and timeout OK')

