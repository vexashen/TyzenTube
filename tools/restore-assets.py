"""Restore lossless asset chunks from a GitHub checkout using Python 3."""
import hashlib
from pathlib import Path
import zlib

root = Path(__file__).resolve().parents[1]
assets = {
    "assets/fonts/noto-sans-cjk.huifont": [
        "18045ac720a729f07c6d16ddf29937242f48e99558946b8c467cf012b6e90ed2",
        12
    ],
    "sce_sys/pic0.dds": [
        "dd8403037dc5469ab6c6b260f9bbd0189c651c7954cfa89df02017e7ee2a5254",
        5
    ],
    "sce_sys/pic1.dds": [
        "69ef72138264402892a1c822c5707753e74e08a67df40d6aea4a7d7765e16808",
        5
    ]
}

for name, (digest, count) in assets.items():
    target = root / name
    if target.exists():
        continue  # Preserve local edits and regenerated artwork.
    prefix = name.replace("/", "_")
    packed = b"".join((root / "build-assets" / f"{prefix}.z{i:02d}").read_bytes()
                      for i in range(count))
    data = zlib.decompress(packed)
    if hashlib.sha256(data).hexdigest() != digest:
        raise SystemExit(f"Asset checksum failed for {name}")
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(data)
