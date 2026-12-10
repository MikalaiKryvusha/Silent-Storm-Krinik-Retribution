"""Verify the settled-navigation export against a captured fixture."""
import argparse
import runpy
import struct
from pathlib import Path
from unittest.mock import patch

from native_save import read_save, take_record


def add_active_executor(body):
    """Keep the saved object and change its production executor field."""
    data = bytearray(body)
    offset = 0
    while offset < len(data):
        blob, end = take_record(data, offset + 1)
        if data[offset] == 7:
            if bytes(blob) != b"\x00" * 4:
                raise AssertionError("the fixture must start without an active executor")
            struct.pack_into("<I", data, end - 4, 1)
            return memoryview(data)
        offset = end
    raise AssertionError("server executor field was missing")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("save", type=Path)
    parser.add_argument("--complete", required=True, type=Path)
    args = parser.parse_args()
    navigation = runpy.run_path(str(Path(__file__).with_name("export-native-movement.py")))
    export = navigation["export_grid"]
    save = read_save(args.save)
    manifest, binary = export(save, args.complete)
    header = struct.Struct("<4s10i4f")
    assert header.unpack_from(binary) == (b"KRNV", 1, 59, 123, 0, 53, 5, 3, 1, 0, 0, -0.625, -0.625, 0.625, 0)
    assert manifest["cell"] == [53, 5]
    assert len(binary) == header.size + 59 * 123 * 17
    lock_offset = header.size + (5 * 59 + 53) * 16 + 8
    assert binary[lock_offset:lock_offset + 2] == b"\x01\x01"
    print("Settled save: 59 x 123 cells, valid transform and the expected two locks.")

    read_mission = navigation["read_mission"]

    def active_mission(data, classes):
        mission, body = read_mission(data, classes)

        def active_body(address, kind):
            payload = body(address, kind)
            return add_active_executor(payload) if kind == navigation["UNIT"] else payload

        return mission, active_body

    with patch.dict(export.__globals__, {"read_mission": active_mission}):
        try:
            export(save, args.complete)
        except ValueError as error:
            assert "stationary" in str(error), error
        else:
            raise AssertionError("a saved active executor was accepted")
    print("Active executor: rejected.")

    try:
        export(save[:32], args.complete)
    except ValueError:
        print("Truncated save: rejected.")
    else:
        raise AssertionError("a truncated save was accepted")


if __name__ == "__main__":
    main()
