"""Build a local .res containing the pinned Entrance flora and rock meshes for Win32."""
import argparse
import hashlib
import struct
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PIN = "ae9231708a0c5e375c67e3bd4615c59fe113cb11"
# Complete Geometries: four vegetation meshes and seven stones, material slot zero.
RECORDS = (333, 335, 1232, 1431, 1924, 1925, 1926, 1927, 1928, 1929, 1930)


def chunk(tag, data):
    length = len(data) << 1
    header = bytes([length]) if length < 256 else struct.pack("<I", length | 1)
    return bytes([tag]) + header + data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    target = parser.parse_args().archive
    payload = bytearray()
    entries = bytearray()
    for key in RECORDS:
        data = subprocess.check_output(["git", "--no-replace-objects", "-C", str(ROOT / "upstream"),
                                        "show", f"{PIN}:Complete/Geometries/{key}"])
        entries += chunk(1, struct.pack("<I", key)) + chunk(2, struct.pack("<2I", 8 + len(payload), len(data)))
        payload += data
    header = chunk(1, chunk(1, entries)) + chunk(0, b"") + chunk(2, b"")
    archive = struct.pack("<2I", 0x95938921, 8 + len(payload)) + payload + header
    target.parent.mkdir(parents=True, exist_ok=True)
    with target.open("xb") as file:
        file.write(archive)
    print(f"{len(RECORDS)} records, {len(archive)} bytes, SHA-256 {hashlib.sha256(archive).hexdigest()}")


if __name__ == "__main__":
    main()
