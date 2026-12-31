"""Offline checks for the 1.36.4 candidate. Run with the ZIP and record paths."""
import hashlib, json, struct, sys, zipfile
from pathlib import Path

archive, record = map(Path, sys.argv[1:])
r = json.loads(record.read_text())
def check(ok, reason):
    if not ok:
        raise SystemExit(reason)

root = "PPSA97425/"
check(r["titleid"] + "/" == root and r["version"] == "1.36.4", "Wrong listing")
check(r["artifact_url"] == r["source_repo"] + "/releases/download/v1.36.4/" + archive.name, "Wrong URL")
check(hashlib.sha256(archive.read_bytes()).hexdigest() == r["sha256"], "Digest mismatch")
with zipfile.ZipFile(archive) as z:
    names = z.namelist()
    check(z.testzip() is None and len(set(names)) == len(names), "Bad ZIP")
    for n in names:
        check(n.startswith(root) and ".." not in n.split("/") and chr(92) not in n, n)
        check(Path(n).name.lower() not in ("auth.json","yt-token.json","welcome.txt") and not n.endswith(".log"), n)
    check(z.getinfo(root+"eboot.bin").file_size > 0, "Missing binary")
    p = json.loads(z.read(root+"sce_sys/param.json"))
    check(p["titleId"] == r["titleid"] and p["contentVersion"] == "01.036.004" and p["applicationCategoryType"] == 65536, "Wrong metadata")
    icon = z.read(root+"sce_sys/icon0.png")
    check(icon.startswith(bytes.fromhex("89504e470d0a1a0a")) and len(icon)<=2097152 and struct.unpack(">II",icon[16:24])==(512,512), "Invalid icon")
    check(icon == (Path(__file__).resolve().parents[1]/"sce_sys/icon0.png").read_bytes(), "Source icon mismatch")
    for doc in ("README.md","NOTES.md"):
        check(b"1.36.4" in z.read(root+"notices/"+doc), doc)
print("Local package checks passed", len(names), r["sha256"])
