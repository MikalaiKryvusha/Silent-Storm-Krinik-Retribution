"""Reconstruction's saved turn-mode, perks and columnar stance-cost inputs."""

import hashlib
import struct

from native_save import chunks, field, uint32


WORLD, WORLD_PLAYER = 0x0251101B, 0x02731131
PERK_TREE, PERK = 0x52612151, 0x52612060
COMPLETE_DB_HASH = "4fba80928fb654c693d845376b79ff649f8b4b6edaeac8b82db7d38de6ef828c"


def int_pairs(data):
    pairs = iter(chunks(data))
    result = {}
    for key_tag, key in pairs:
        item = next(pairs, None)
        if key_tag != 1 or item is None or item[0] != 2:
            raise ValueError("invalid native hash-map entries")
        key_id = uint32(key)
        if key_id in result:
            raise ValueError("duplicate hash-map key")
        result[key_id] = uint32(item[1])
    return result


def has_perk(rpg, body, perk_id):
    tree_id = uint32(field(rpg, 17))
    taken = False
    if tree_id:
        refs = int_pairs(field(body(tree_id, PERK_TREE), 2))
        if refs.get(perk_id):
            entry = body(refs[perk_id], PERK)
            flag = bytes(field(entry, 4))
            if uint32(field(field(entry, 2), 1)) != perk_id or flag not in (b"\x00", b"\x01"):
                raise ValueError("invalid saved perk")
            taken = flag == b"\x01"
    return taken


def saved_stance(mission, rpg, body, raw_ap, cap, frozen, pose):
    world = body(uint32(field(mission, 10)), WORLD)
    owner = 0
    for tag, interrupt in chunks(field(field(world, 1), 2)):
        if tag != 1:
            raise ValueError("invalid interrupt stack")
        owner = uint32(field(interrupt, 2))
    if owner:
        body(owner, WORLD_PLAYER)
    return {
        "pose": pose, "currentAP": raw_ap, "maxAP": cap, "frozenToMax": frozen,
        "realTime": owner == 0, "cheatFlags": uint32(field(rpg, 9)), "hasCheapPose": has_perk(rpg, body, 7),
    }


def stance_costs(path, ap_record=21):
    # This diagnostic is deliberately bound to the baseline. Hash first, since
    # an absent ID has a legitimate engine fallback only after a real table read.
    with path.open("rb") as stream:
        data = stream.read(34_596_564)
    if hashlib.sha256(data).hexdigest() != COMPLETE_DB_HASH:
        raise ValueError("stance cost database differs from pinned Complete/game.db")
    root = memoryview(data)
    refs = int_pairs(field(field(root, 1), 1))
    needed = {refs.get(0x7e): 0x7e, refs.get(101): 101}
    tables = {}
    for tag, obj in chunks(field(root, 2)):
        addr = uint32(field(obj, 0))
        if tag == 1 and addr in needed:
            tables[needed[addr]] = field(obj, 1)
    if 0x7e not in tables or 101 not in tables:
        raise ValueError("required RPGAP or perk table missing")

    def named_row(table, record_id, float_columns=False):
        names = [bytes(name).decode("ascii") for _, name in chunks(field(table, 6))]
        for index, (_, entry) in enumerate(chunks(field(table, 2))):
            raw = field(entry, 2)
            values = struct.unpack(f"<{len(names)}i", raw)
            if values[names.index("ID")] != record_id:
                continue
            if float_columns:
                names = [bytes(name).decode("ascii") for _, name in chunks(field(table, 7))]
                row = next(v for i, (_, v) in enumerate(chunks(field(table, 3))) if i == index)
                values = struct.unpack(f"<{len(names)}f", field(row, 2))
            return dict(zip(names, values))
        return None

    cost = named_row(tables[0x7e], ap_record)
    cheap = named_row(tables[101], 7, True)
    if cheap is None or "Param1" not in cheap or (cost is not None and "AP" not in cost):
        raise ValueError("stance cost columns missing")
    return {"baseCostPresent": cost is not None, "baseCostAP": cost["AP"] if cost else 0,
            "cheapPoseParameter": cheap["Param1"]}
