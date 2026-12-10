"""Read a campaign's current zone and party through the active Win32 mission."""

import argparse
import json
from pathlib import Path

from native_save import chunks, field, read_mission, read_save, uint32


def campaign_state(path):
    game, zone, player, merc = 0x02511015, 0x50982101, 0x53082180, 0x24051150
    mission, body = read_mission(read_save(path), {game, zone, player, merc}, whole_mission=True)
    campaign = body(uint32(field(field(mission, 1), 2)), game)

    def db_id(obj, tag):
        return uint32(field(field(obj, tag), 1))

    players = []
    for tag, ref in chunks(field(campaign, 11)):
        if tag != 1:
            raise ValueError("unexpected global player record")
        global_player = body(uint32(ref), player)
        roster = []
        for unit_tag, unit_ref in chunks(field(global_player, 5)):
            if unit_tag != 1:
                raise ValueError("unexpected mercenary record")
            unit = body(uint32(unit_ref), merc)
            roster.append(db_id(unit, 5))
        players.append({"side": db_id(global_player, 4), "mercs": roster})
    current_zone = uint32(field(campaign, 9))
    active_zone = body(current_zone, zone) if current_zone else None
    passed = bytes(field(active_zone, 14)) if active_zone is not None else b"\0"
    if passed not in (b"\x00", b"\x01"):
        raise ValueError("invalid zone passed flag")
    template = int.from_bytes(field(campaign, 8), "little", signed=True)
    return {"map": uint32(field(campaign, 4)), "difficulty": db_id(campaign, 12),
            "zone": db_id(active_zone, 10) if active_zone is not None else None, "zonePassed": passed == b"\x01",
            "mission": template, "variant": uint32(field(mission, 3)), "players": players}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("save", type=Path)
    try:
        print(json.dumps(campaign_state(parser.parse_args().save)))
    except (OSError, ValueError) as error:
        parser.exit(1, f"Could not read the campaign: {error}\n")
