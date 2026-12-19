#!/usr/bin/env python3
"""Generate src/veh_db.h from live GTA VI PPSA38500 01.002.001 memory via ps5debug-NG."""

import struct
from ps5dbg import PS5Debug

HOST = "192.168.2.50"
PORT = 744
PID = 95

CLS_MAP = {
    # Specific specialty classes (higher priority = 2)
    0x14C59A69: ("QNAV_VCLS_DONK", 2),
    0x538CA0B1: ("QNAV_VCLS_LOWRIDER", 2),
    0x0BFB3549: ("QNAV_VCLS_HOTROD", 2),
    0xEC436D7D: ("QNAV_VCLS_CHOPPER", 2),
    0x1083FA98: ("QNAV_VCLS_RACE_BIKE", 2),
    0xC4269A87: ("QNAV_VCLS_STREET_RACER", 2),
    0xEF75042E: ("QNAV_VCLS_STOCK_CAR", 2),
    0x95DE1872: ("QNAV_VCLS_OFFROAD", 2),  # Mudder
    0xD9CEA805: ("QNAV_VCLS_OFFROAD", 2),  # All-Terrain
    0x6AE45D85: ("QNAV_VCLS_THROWBACK", 2),
    # Broad vehicle classes (priority = 1)
    0x033CCE2A: ("QNAV_VCLS_MUSCLE", 1),
    0x710CFC13: ("QNAV_VCLS_SUPER", 1),
    0xADA488A5: ("QNAV_VCLS_SPORTS", 1),
    0x4BAA5493: ("QNAV_VCLS_BIKE", 1),
    0xB8941F25: ("QNAV_VCLS_OFFROAD", 1),
    0x9D519723: ("QNAV_VCLS_PICKUP", 1),
    0x0B02E1A1: ("QNAV_VCLS_SUV", 1),
    0xBCD8B5EB: ("QNAV_VCLS_COUPE", 1),
    0x6B7E61E9: ("QNAV_VCLS_SEDAN", 1),
    0x4CA5CF34: ("QNAV_VCLS_VAN_TRUCK", 1),  # Vans
    0x3B11704E: ("QNAV_VCLS_VAN_TRUCK", 1),  # Trucks
    0x2A4AE952: ("QNAV_VCLS_OTHER", 1),      # Utility Vehicles
    0x3CF36D11: ("QNAV_VCLS_OTHER", 1),      # Emergency
    0xEC0CA4F5: ("QNAV_VCLS_OTHER", 1),      # Military
    0x628DF7D1: ("QNAV_VCLS_OTHER", 1),      # Industrial
    0x9FA6DD9F: ("QNAV_VCLS_OTHER", 1),      # Transport
    0x9849B230: ("QNAV_VCLS_OTHER", 1),      # Watercraft
    0xA859FC1A: ("QNAV_VCLS_OTHER", 1),      # Aircraft
    0x4EE55DC8: ("QNAV_VCLS_OTHER", 1),      # Pedal Power
}


def main():
    d = PS5Debug(HOST, PORT)
    d.connect()
    d.authenticate()

    def rd(addr, sz):
        out = bytearray()
        while len(out) < sz:
            chunk = min(0x100000, sz - len(out))
            out.extend(d.read(PID, addr + len(out), chunk))
        return bytes(out)

    # Load GXT2 names for comments
    gxt = {}
    try:
        gxt_tbl = rd(0x80616400060, 0x100000)
        sbuf = rd(0x80616500000, 0x300000)
        for o in range(0, len(gxt_tbl), 16):
            h, p = struct.unpack_from("<I4xQ", gxt_tbl, o)
            if not h or not (0x80616700000 <= p < 0x80616800000):
                continue
            sp = struct.unpack_from("<Q", sbuf, p - 0x80616500000 + 8)[0]
            if not (0x80616500000 <= sp < 0x80616800000):
                continue
            off = sp - 0x80616500000
            end = sbuf.find(b"\x00", off, off + 80)
            if end > off:
                gxt[h] = sbuf[off:end].decode("utf-8", "ignore")
    except Exception as e:
        print("GXT2 skipped:", e)

    # 1) Read sorted (model_hash, class_hash) table
    t141_raw = rd(0x10141E7EA0, 0x10141E9E30 - 0x10141E7EA0)
    print(f"Read t141_raw: {len(t141_raw)} bytes ({len(t141_raw)//8} entries)")

    entries = {}  # model_hash -> [cls_enum, prio, is_ev]
    dups = 0
    for o in range(0, len(t141_raw), 8):
        mh, ch = struct.unpack_from("<II", t141_raw, o)
        if ch in CLS_MAP:
            en, prio = CLS_MAP[ch]
            if mh in entries:
                dups += 1
                if prio > entries[mh][1]:
                    entries[mh][0] = en
                    entries[mh][1] = prio
            else:
                entries[mh] = [en, prio, 0]
    print(f"Matched vehicle class entries: {len(entries)} (dups resolved: {dups})")

    # 2) Read audVehicleAudioConfig lookup table for true EV flag
    aud_tbl = rd(0x100DDAF800, 0x100DDB1200 - 0x100DDAF800)
    aud_base = 0x100D076128
    aud_buf = rd(aud_base + 0x00B50000, 0x00070000)

    ev_found = []
    for o in range(0, len(aud_tbl), 8):
        mh, off = struct.unpack_from("<II", aud_tbl, o)
        if 0x00B50000 <= off < 0x00BC0000:
            rel = off - 0x00B50000
            if rel + 0x70 <= len(aud_buf):
                v64 = struct.unpack_from("<I", aud_buf, rel + 0x64)[0]
                v68 = struct.unpack_from("<I", aud_buf, rel + 0x68)[0]
                if v64 == 0x116 and v68 == 0xAAAAAAAA:
                    ev_found.append((mh, gxt.get(mh, hex(mh))))
                    if mh in entries:
                        entries[mh][2] = 1
                    else:
                        entries[mh] = ["QNAV_VCLS_UNKNOWN", 0, 1]

    d.close()

    print(f"True EVs (+0x64==0x116 && +0x68==0xaaaaaaaa): {len(ev_found)}")
    for mh, nm in ev_found:
        print(f"  EV 0x{mh:08X}  {nm:<24}  cls={entries[mh][0]}")

    for nm, mh in [
        ("Tulip M-100", 0x1004EDA4),
        ("Raiden", 0xA4D99B7D),
        ("Neon", 0x91CA96EE),
        ("FAN-E", 0x015E402D),
        ("Pulsebike", 0x0535315E),
    ]:
        print(f"Check {nm:<14} 0x{mh:08X} -> {entries.get(mh)}")

    sorted_keys = sorted(entries.keys())
    lines = [
        "#pragma once",
        "",
        "/* Auto-generated from live GTA VI PPSA38500 01.002.001 vehicle metadata.",
        " * Class source: 0x10141e7ea0..0x10141e9e30",
        " * EV source:    0x100ddaf800..0x100ddb0a00 -> audVehicleAudioConfig (+0x64==0x116 && +0x68==0xaaaaaaaa)",
        " */",
        "",
        "#include <stddef.h>",
        "#include <stdint.h>",
        "",
        "enum qnav_veh_class {",
        "    QNAV_VCLS_UNKNOWN = 0,",
        "    QNAV_VCLS_MUSCLE,",
        "    QNAV_VCLS_SUPER,",
        "    QNAV_VCLS_SPORTS,",
        "    QNAV_VCLS_STREET_RACER,",
        "    QNAV_VCLS_STOCK_CAR,",
        "    QNAV_VCLS_COUPE,",
        "    QNAV_VCLS_SEDAN,",
        "    QNAV_VCLS_DONK,",
        "    QNAV_VCLS_LOWRIDER,",
        "    QNAV_VCLS_HOTROD,",
        "    QNAV_VCLS_THROWBACK,",
        "    QNAV_VCLS_OFFROAD,",
        "    QNAV_VCLS_PICKUP,",
        "    QNAV_VCLS_SUV,",
        "    QNAV_VCLS_VAN_TRUCK,",
        "    QNAV_VCLS_BIKE,",
        "    QNAV_VCLS_CHOPPER,",
        "    QNAV_VCLS_RACE_BIKE,",
        "    QNAV_VCLS_OTHER",
        "};",
        "",
        "struct qnav_veh_entry {",
        "    uint32_t model_hash;",
        "    uint8_t  veh_class;",
        "    uint8_t  is_ev;",
        "    uint16_t pad;",
        "};",
        "",
        "static const struct qnav_veh_entry QNAV_VEH_DB[] = {",
    ]

    for mh in sorted_keys:
        en, _, is_ev = entries[mh]
        nm = gxt.get(mh, "").replace("*/", "").replace("\n", " ").strip()
        cmt = f" /* {nm} */" if nm else ""
        lines.append(f"    {{ 0x{mh:08X}u, {en:<22}, {is_ev}u, 0u }},{cmt}")

    lines += [
        "};",
        "",
        "#define QNAV_VEH_DB_COUNT (sizeof(QNAV_VEH_DB) / sizeof(QNAV_VEH_DB[0]))",
        "",
        "static inline const struct qnav_veh_entry *qnav_veh_lookup(uint32_t model_hash) {",
        "    size_t lo = 0, hi = QNAV_VEH_DB_COUNT;",
        "    while (lo < hi) {",
        "        size_t mid = lo + (hi - lo) / 2u;",
        "        uint32_t cur = QNAV_VEH_DB[mid].model_hash;",
        "        if (cur == model_hash) return &QNAV_VEH_DB[mid];",
        "        if (cur < model_hash) lo = mid + 1u;",
        "        else hi = mid;",
        "    }",
        "    return NULL;",
        "}",
        "",
        "static inline const char *qnav_veh_class_name(uint8_t cls) {",
        "    switch (cls) {",
        '        case QNAV_VCLS_MUSCLE:       return "Muscle";',
        '        case QNAV_VCLS_SUPER:        return "Super";',
        '        case QNAV_VCLS_SPORTS:       return "Sports";',
        '        case QNAV_VCLS_STREET_RACER: return "StreetRacer";',
        '        case QNAV_VCLS_STOCK_CAR:    return "StockCar";',
        '        case QNAV_VCLS_COUPE:        return "Coupe";',
        '        case QNAV_VCLS_SEDAN:        return "Sedan";',
        '        case QNAV_VCLS_DONK:         return "Donk";',
        '        case QNAV_VCLS_LOWRIDER:     return "Lowrider";',
        '        case QNAV_VCLS_HOTROD:       return "HotRod";',
        '        case QNAV_VCLS_THROWBACK:    return "Throwback";',
        '        case QNAV_VCLS_OFFROAD:      return "OffRoad";',
        '        case QNAV_VCLS_PICKUP:       return "Pickup";',
        '        case QNAV_VCLS_SUV:          return "SUV";',
        '        case QNAV_VCLS_VAN_TRUCK:    return "VanTruck";',
        '        case QNAV_VCLS_BIKE:         return "Bike";',
        '        case QNAV_VCLS_CHOPPER:      return "Chopper";',
        '        case QNAV_VCLS_RACE_BIKE:    return "RaceBike";',
        '        case QNAV_VCLS_OTHER:        return "Other";',
        '        default:                     return "Unknown";',
        "    }",
        "}",
        "",
        "/* GTA VI specialty mod shop style hashes mapped from vehicle class. */",
        "static inline int qnav_style_matches_veh_specialty(uint32_t style, uint8_t cls) {",
        "    switch (cls) {",
        "        case QNAV_VCLS_MUSCLE:",
        "            return style == 0x7AC08618u || style == 0xEC0FFCD0u; /* Capri Classic, Stockyard Speedshop */",
        "        case QNAV_VCLS_HOTROD:",
        "            return style == 0xEC0FFCD0u || style == 0x7AC08618u; /* Stockyard Speedshop, Capri Classic */",
        "        case QNAV_VCLS_DONK:",
        "            return style == 0x38BDCA70u; /* Rideout Customs */",
        "        case QNAV_VCLS_LOWRIDER:",
        "            return style == 0xC5CA9293u; /* Lowballers Customs */",
        "        case QNAV_VCLS_SUPER:",
        "            return style == 0x19352B37u || style == 0x483BBFABu; /* Euroform Automotive, Whisler Motorsport */",
        "        case QNAV_VCLS_SPORTS:",
        "        case QNAV_VCLS_STREET_RACER:",
        "            return style == 0xBE6BE285u || style == 0x483BBFABu || style == 0x19352B37u; /* Vice Auto, Whisler, Euroform */",
        "        case QNAV_VCLS_STOCK_CAR:",
        "            return style == 0x483BBFABu; /* Whisler Motorsport */",
        "        case QNAV_VCLS_THROWBACK:",
        "            return style == 0x81D65F88u; /* Coastal Auto Care */",
        "        case QNAV_VCLS_COUPE:",
        "            return style == 0xBE6BE285u || style == 0x81D65F88u || style == 0x19352B37u; /* Vice Auto, Coastal, Euroform */",
        "        case QNAV_VCLS_SEDAN:",
        "            return style == 0x38BDCA70u || style == 0xC5CA9293u || style == 0x6E0C16BBu || style == 0x81D65F88u;",
        "        case QNAV_VCLS_OFFROAD:",
        "        case QNAV_VCLS_PICKUP:",
        "        case QNAV_VCLS_SUV:",
        "            return style == 0x0F7779E7u; /* Wasteland Off-Road / One-Eyed Willie's */",
        "        case QNAV_VCLS_VAN_TRUCK:",
        "            return style == 0x6E0C16BBu || style == 0x0F7779E7u; /* Vice Vinyl, Wasteland Off-Road */",
        "        case QNAV_VCLS_CHOPPER:",
        "            return style == 0x0C5C458Bu; /* Ledford Motorcycle Workshop */",
        "        case QNAV_VCLS_RACE_BIKE:",
        "            return style == 0x5BCF0523u || style == 0x35DC6183u || style == 0x0C5C458Bu; /* Two Wheel Fury, Ledford */",
        "        case QNAV_VCLS_BIKE:",
        "            return style == 0x0C5C458Bu || style == 0x4FDC4A20u || style == 0x5BCF0523u || style == 0x35DC6183u;",
        "        default:",
        "            return 0;",
        "    }",
        "}",
        "",
    ]

    out_path = r"C:\Users\amirh\.gemini\antigravity\scratch\gta6-quick-nav\src\veh_db.h"
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print(f"Wrote {out_path} with {len(sorted_keys)} entries.")


if __name__ == "__main__":
    main()
