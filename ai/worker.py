"""Developer-only local worker. A trusted manifest ships with the application."""
import hashlib
import io
import json
from pathlib import Path
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'build/ai-runtime'))
PACK = Path(__file__).with_name('yamnet-v1.json')
LENGTH = 15600

def verify(data, meta):
    contract = (meta['schema'], meta['input'], meta['output'], meta['policy'])
    if contract != (1, 'mono-f32le-16000-15600-v1', 'audioset-521-v1', 'advisory-only'):
        raise ValueError('unsupported model contract')
    if hashlib.sha256(data).hexdigest() != meta['sha256']:
        raise ValueError('model checksum mismatch')

def send(**fields):
    print(json.dumps(dict(protocol=1, **fields)), flush=True)

def run(path):
    meta = json.loads(PACK.read_text())
    with path.open('rb') as f:
        data = f.read(8 * 1024 * 1024 + 1)
    verify(data, meta)
    import numpy as np
    from ai_edge_litert.interpreter import Interpreter
    with zipfile.ZipFile(io.BytesIO(data)) as archive:
        labels = archive.read('yamnet_label_list.txt').decode().splitlines()
    model = Interpreter(model_content=data, num_threads=1)
    model.allocate_tensors()
    x, = model.get_input_details()
    y, = model.get_output_details()
    if (tuple(x['shape']) != (LENGTH,) or tuple(y['shape']) != (1,521)
        or len(labels) != 521 or x['dtype'] != np.float32 or y['dtype'] != np.float32):
        raise ValueError('invalid tensor layout')
    send(status='ready', model=meta['id'])
    stream = sys.stdin.buffer
    while True:
        command = stream.read(1)
        if not command:
            return
        if command == b'P':
            send(status='alive')
            continue
        if command != b'A':
            raise ValueError('bad protocol')
        raw = stream.read(LENGTH * 4)
        if len(raw) != LENGTH * 4:
            raise ValueError('short frame')
        signal = np.frombuffer(raw, dtype='<f4')
        if not np.isfinite(signal).all() or np.max(np.abs(signal)) > 1:
            raise ValueError('invalid samples')
        model.set_tensor(x['index'], signal)
        model.invoke()
        scores = model.get_tensor(y['index'])[0]
        if not np.isfinite(scores).all():
            raise ValueError('invalid result')
        send(status='tags', model=meta['id'], top=[
            [labels[i], float(scores[i])] for i in scores.argsort()[-3:][::-1]])

if __name__ == '__main__':
    try:
        run(Path(sys.argv[1]))
    except Exception as err:
        send(status='unavailable', reason=type(err).__name__)
        sys.exit(2)
