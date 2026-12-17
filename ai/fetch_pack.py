"""Fetch only the pinned dev pack. No user content is sent."""
import json
from pathlib import Path
import tempfile
import urllib.request
from worker import PACK, ROOT, verify

meta = json.loads(PACK.read_text())
dest = ROOT / 'build' / 'packs' / meta['id'] / 'yamnet.tflite'
dest.parent.mkdir(parents=True, exist_ok=True)
if dest.exists():
    verify(dest.read_bytes(), meta)
else:
    with urllib.request.urlopen(meta['source'], timeout=30) as src:
        data = src.read(8 * 1024 * 1024 + 1)
    verify(data, meta)
    with tempfile.NamedTemporaryFile(dir=dest.parent, delete=False) as tmp:
        tmp.write(data)
    stage = Path(tmp.name)
    try:
        verify(stage.read_bytes(), meta)
        stage.rename(dest)
    finally:
        stage.unlink(missing_ok=True)
print('Verified', meta['id'], dest.stat().st_size)
