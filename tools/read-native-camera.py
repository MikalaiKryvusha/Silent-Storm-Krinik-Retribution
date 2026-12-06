"""Read the active player's tactical camera from a Reconstruction mission save.

The format is pinned to Reconstruction 37357c5 (FileIO/BasicChunk1.cpp,
Cruncher.cpp, Main/iSaveManager.h, iMission.h, PlayerTracker.h and Camera.cpp).
This diagnostic reads native saves without loading game code or assets.
"""

import argparse
import json
import math
import struct
from pathlib import Path


MISSION = 0xB251121B
PLAYER_TRACKER = 0xB2022800
TACTICAL_CAMERA = 0xF2221130
SLOT_MAGIC = (0x828CA022, 0x818B9F21)
SLOT_HEADER_BYTES = 8 + 320 * 200 * 4
MAX_CHUNK = 100_000_000  # ReadShortChunkSave's limit
MAX_FILE = MAX_CHUNK * 3 + SLOT_HEADER_BYTES + 1024


def uint32(data):
    if len(data) != 4:
        raise ValueError("expected a four-byte field")
    return struct.unpack("<I", data)[0]


def take_record(data, offset):
    """Lengths use one byte or four, with bit zero indicating the wide form."""
    if offset >= len(data):
        raise ValueError("missing length")
    width = 4 if data[offset] & 1 else 1
    if offset + width > len(data):
        raise ValueError("truncated length")
    size = int.from_bytes(data[offset:offset + width], "little") >> 1
    start = offset + width
    end = start + size
    if size > MAX_CHUNK or end > len(data):
        raise ValueError("chunk extends past its bounds")
    return data[start:end], end


def chunks(data):
    offset = 0
    while offset < len(data):
        tag = data[offset]
        payload, offset = take_record(data, offset + 1)
        yield tag, payload


def field(data, wanted):
    result = None
    for tag, payload in chunks(data):
        if tag == wanted:
            if result is not None:
                raise ValueError(f"duplicate field {wanted}")
            result = payload
    if result is None:
        raise ValueError(f"missing field {wanted}")
    return result


class PackedReader:
    """CBitStream retains pending control bits while literals consume raw bytes."""

    def __init__(self, data):
        self.data = data
        self.offset = 4
        self.pending = 0
        self.available = 0

    def byte(self):
        if self.offset >= len(self.data):
            raise ValueError("truncated packed payload")
        value = self.data[self.offset]
        self.offset += 1
        return value

    def bits(self, width=1):
        while self.available < width:
            self.pending |= self.byte() << self.available
            self.available += 8
        value = self.pending & ((1 << width) - 1)
        self.pending >>= width
        self.available -= width
        return value

    def length(self):
        bit = self.bits
        if not bit():
            return 4 if bit() else 2
        if not bit():
            if not bit():
                return bit(3) + 11 if bit() else 3
            return bit(2) + 7
        if not bit():
            return bit(6) + 35 if bit() else 5
        if not bit():
            return 6
        return bit(7) + 99 if bit() else bit(4) + 19

    def distance_code(self):
        bit = self.bits
        if bit():
            return bit(10) + 354 if bit() else bit(12) + 1378
        if bit():
            return bit(8) + 98 if bit() else bit(6) + 34
        if not bit():
            return bit(2) + 2 if bit() else bit(3) + 10
        if not bit():
            return bit(2) + 6
        return bit(1) if bit() else bit(4) + 18


def unpack(data):
    size = uint32(data[:4])
    if size > MAX_CHUNK:
        raise ValueError("unpacked payload exceeds the chunk limit")
    stream = PackedReader(data)
    output = bytearray()
    while len(output) < size:
        if not stream.bits():
            output.append(stream.byte())
            continue
        length = stream.length()
        distance = (stream.distance_code() & 1023) + 1
        # Cruncher.cpp seeds ring slot 0x3ff with zero before the first byte.
        if distance > len(output) + 1:
            raise ValueError("match precedes the compressor's seeded history")
        for _ in range(min(length, size - len(output))):
            output.append(output[-distance] if distance <= len(output) else 0)
    return memoryview(output)


def read_camera(data):
    data = memoryview(data)
    if uint32(data[:4]) in SLOT_MAGIC:
        if len(data) < SLOT_HEADER_BYTES:
            raise ValueError("truncated slot header")
        offset = SLOT_HEADER_BYTES
        for _ in range(uint32(data[4:8])):
            _, offset = take_record(data, offset)
        data = data[offset:]

    top = {}
    for tag, payload in chunks(data):
        if tag in top:
            raise ValueError(f"duplicate outer chunk {tag}")
        top[tag] = payload
    if not {0, 1, 2}.issubset(top):
        raise ValueError("missing object table, interface list or object data")
    if 4 in top and uint32(top[4]) not in (0, 1):
        raise ValueError("unsupported snapshot version")
    if 3 in top:
        if top[3] != b"A3\0":
            raise ValueError("unknown packing marker")
        for tag in (0, 1, 2):
            top[tag] = unpack(top[tag])

    object_refs = {}
    seen = set()
    if len(top[0]) % 9:
        raise ValueError("incomplete object-table entry")
    for kind, address, valid in struct.iter_unpack("<IIB", top[0]):
        if address in seen:
            raise ValueError("duplicate serialized address")
        seen.add(address)
        if kind in (MISSION, PLAYER_TRACKER, TACTICAL_CAMERA) and valid:
            if not address:
                raise ValueError("invalid or duplicate object reference")
            object_refs[address] = kind

    # Restrict the root to the serialized interface stack, then follow pointer
    # fields by object ID. Several valid camera records can coexist in one save.
    roots = [uint32(ref) for tag, ref in chunks(field(top[1], 2)) if tag == 1]
    missions = [ref for ref in roots if object_refs.get(ref) == MISSION]
    if len(missions) != 1:
        raise ValueError("expected one mission in the saved interface stack")

    bodies = {}
    for tag, obj in chunks(top[2]):
        if tag != 1:
            continue
        address = uint32(field(obj, 0))
        if address in object_refs:
            if address in bodies:
                raise ValueError("duplicate serialized object body")
            bodies[address] = field(obj, 1)

    def body(address, kind):
        if object_refs.get(address) != kind or address not in bodies:
            raise ValueError(f"broken reference to class {kind:#x}")
        return bodies[address]

    mission_base = field(body(missions[0], MISSION), 1)
    active_player = uint32(field(mission_base, 11))
    player_camera = uint32(field(body(active_player, PLAYER_TRACKER), 10))
    base_camera = field(body(player_camera, TACTICAL_CAMERA), 1)
    record = field(base_camera, 6)
    if len(record) != 32:
        raise ValueError("unexpected camera placement size")
    placement = struct.unpack("<8f", record)
    if not all(math.isfinite(value) for value in placement):
        raise ValueError("camera placement contains a nonfinite value")
    rod, pitch, yaw, roll, fov, x, y, z = placement
    return {"activePlayerCamera": {"anchor": [x, y, z], "rod": rod,
                                   "pitch": pitch, "yaw": yaw, "roll": roll, "fov": fov}}


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("save", type=Path, help="raw restart.sav or named slot game.sav")
    args = parser.parse_args()
    try:
        with args.save.open("rb") as stream:
            data = stream.read(MAX_FILE + 1)
        if len(data) > MAX_FILE:
            raise ValueError("save exceeds the input limit")
        result = read_camera(data)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Cannot read camera: {error}\n")
    print(json.dumps(result, allow_nan=False))


if __name__ == "__main__":
    main()
