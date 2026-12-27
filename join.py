"""Reassemble one or both large PNGs beside their downloaded parts. Python 3.8+."""
from hashlib import sha256
from pathlib import Path
from tempfile import NamedTemporaryFile
import argparse
import os

FILES = {
    "echo-32000.png": (2531854978, "81905e097bb9af88e91e1ee300ea33e88a98ecd006eaaae740b16e4d936632d1"),
    "unreachable-32000.png": (2387547155, "4a0457fd9baf96114624646c1fab8a008f7f0434619f0aed1e7830fd3bad4c85"),
}


def join(folder, name, size, expected):
    target = folder / name
    parts = [folder / (name + suffix) for suffix in (".001", ".002")]
    if not any(p.is_file() for p in parts):
        return False
    if target.exists():
        print(f"Already exists, left unchanged: {target}")
        return True
    if not all(p.is_file() for p in parts):
        raise ValueError(f"Two files required: {parts[0].name} and {parts[1].name}")
    if sum(p.stat().st_size for p in parts) != size:
        raise ValueError(f"Incomplete download: {name}")
    digest = sha256()
    with NamedTemporaryFile(dir=folder, prefix=name + ".", suffix=".tmp", delete=False) as out:
        tmp = Path(out.name)
    try:
        with tmp.open("wb") as stream:
            for part in parts:
                with part.open("rb") as src:
                    while True:
                        chunk = src.read(4 * 1024 * 1024)
                        if not chunk:
                            break
                        digest.update(chunk)
                        stream.write(chunk)
        if digest.hexdigest() != expected:
            raise ValueError(f"SHA-256 verification failed: {name}")
        if os.name == "nt":
            tmp.rename(target)  # Windows refuses to replace an existing destination.
        else:
            os.link(tmp, target)
        print(f"Verified: {target}")
    finally:
        if tmp.exists():
            tmp.unlink()
    return True


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", nargs="?", default=Path(__file__).resolve().parent, type=Path)
    args = parser.parse_args()
    found = False
    errors = []
    for name, info in FILES.items():
        try:
            found |= join(args.directory, name, *info)
        except (OSError, ValueError) as exc:
            errors.append(str(exc))
    if errors:
        parser.exit(1, "\n".join(errors) + "\n")
    if not found:
        parser.error("Place the .001 and .002 files beside this script or pass their directory.")


if __name__ == "__main__":
    main()

