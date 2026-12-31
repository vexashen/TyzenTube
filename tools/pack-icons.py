"""Lossless texture packing. Run after changing assets/icons."""
from pathlib import Path
import struct
from PIL import Image
root=Path(__file__).resolve().parents[1]/'assets/icons'
with (root/'textures.bin').open('wb') as out:
    out.write(b'ICN1')
    for p in sorted(root.glob('*.png')):
        key=p.stem.encode()
        im=Image.open(p).convert('RGBA')
        assert len(key)<64 and max(im.size)<=2048
        out.write(struct.pack('<III',len(key),*im.size))
        out.write(key)
        out.write(im.tobytes())
