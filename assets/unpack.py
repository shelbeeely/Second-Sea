"""Install prepared files without replacing local edits. Run from the repo root."""

import argparse
import hashlib
import lzma
from pathlib import Path
import shutil
import tarfile
import tempfile

root = Path(__file__).resolve().parent
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument(
    "--studies", action="store_true", help="also unpack editable scenes"
)
parser.add_argument(
    "--wardrobe", action="store_true", help="also unpack the masks, hats and props and the Splicer collection, which the film does not draw yet"
)
parser.add_argument("--out", type=Path, default=root.parent / "local-assets")
args = parser.parse_args()
checks = {
    Path(name).name: digest
    for digest, name in (
        line.split() for line in (root / "SHA256SUMS").read_text().splitlines()
    )
}


def checked(name):
    data = (root / name).read_bytes()
    if hashlib.sha256(data).hexdigest() != checks[name]:
        raise ValueError(f"Failed checksum for {name}")
    return data


def unpack(names, folder):
    import io

    archive = io.BytesIO(b"".join(checked(name) for name in names))
    with tarfile.open(fileobj=archive, mode="r:xz") as f:
        for item in f:
            if item.isdir():
                continue
            if (
                not item.isfile()
                or Path(item.name).is_absolute()
                or ".." in Path(item.name).parts
            ):
                raise ValueError(item.name)
            path = folder / item.name
            path.parent.mkdir(parents=True, exist_ok=True)
            with f.extractfile(item) as source, path.open("xb") as target:
                shutil.copyfileobj(source, target)


with tempfile.TemporaryDirectory() as tmp:
    stage = Path(tmp)
    unpack(["production.tar.xz"], stage)
    (stage / "center.rgb").write_bytes(lzma.decompress(checked("center.rgb.xz")))
    (stage / "jack.jtx").write_bytes(lzma.decompress(checked("jack.jtx.xz")))
    (stage / "jack.bin").write_bytes(lzma.decompress(checked("jack.bin.xz")))
    (stage / "rooms.bin").write_bytes(lzma.decompress(checked("rooms.bin.xz")))
    for name in ("cloth.bin", "wardrobe.bin", "hand.bin"):   # the passengers of DF-0301
        (stage / name).write_bytes(lzma.decompress(checked(name + ".xz")))
    if args.wardrobe:
        unpack(["splicers.tar.xz"], stage)
        unpack(["handheld.tar.xz"], stage)
        (stage / "things.bin").write_bytes(lzma.decompress(checked("things.bin.xz")))
    if args.studies:
        unpack(sorted(name for name in checks if name.startswith("studies.")), stage)
    files = [p for p in stage.rglob("*") if p.is_file()]
    for path in files:
        if path.relative_to(stage) == Path("reach.bin"):
            continue  # retired hand payload; Jack uses his own rig
        target = args.out / path.relative_to(stage)
        if not target.resolve().is_relative_to(args.out.resolve()):
            raise ValueError(target)
        if target.exists():
            continue
        target.parent.mkdir(parents=True, exist_ok=True)
        with path.open("rb") as source, target.open("xb") as dest:
            shutil.copyfileobj(source, dest)
    print(f"Prepared {len(files)} paths in {args.out}, retaining existing files")
