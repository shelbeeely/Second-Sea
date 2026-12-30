"""What goes with the splicers' clothes: masks, hats, wigs, glasses, a flower, a belt of dynamite, and what lies about (owner,
2026-12-30: "I want to adapt all these accessories too"). The owner's archive of the game's own models, REF-28 in the asset
register, was looked at and measured. Nothing of it is in here: every piece is worked out by masks.py, hats.py and props.py.

    python3 -m director.accessories [NAME ...]    makes them and writes local-assets/things.bin and assets/things.bin.xz

Units and bones are those of tailor.py. src/things.h reads the file and puts them on people."""

import lzma
import pickle
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np

from director import hats, masks, props
from director.act_jack import unit
from director.sculpt import face
from director.wardrobe import KINDS, number

FINE = 2000
PROP, HEAD, BODY = 0, 1, 2
BALD, NEAT = 1, 2                                                           # it hides all their hair; what they have in their hair is taken off for it

# A mask presses the hair flat over the brow, and a hat where it sits: a place, and the way it is pressed from.
MASK = [((0, 7.6, .02), (0, .10, 1))]
HAT = lambda y, tilt: hats.press((0, y, -.44), tilt, -.06)
LINING, SEAM = ("sack", "7a6a54", "7a6a54", .5), ("cotton", "8a7a5e")
OLD = lambda a, b="8a7a60": ("lacquer", a, b, 2.)                            # chalky, chipped and stained
GOLD = ("gilt", "b0803a", "4a1c10")
STEEL, BRASS = ("steel", "a8a6a0", "3a2216", .3), ("metal", "b98f4a")
# name: how it is made, where it is worn, what it does to the hair, where it presses it flat, and its colours: of each stuff
# its kind, its colour, a second one, and how large its pattern is.
THINGS = dict(
    rabbit=(masks.rabbit, HEAD, NEAT, MASK, dict(
        black=dict(lacquer=("lacquer", "1c1714", "0c0a09"), gilt=GOLD, lining=LINING, stone=("jewel", "7c1218")),
        white=dict(lacquer=OLD("ddd6c4"), gilt=OLD("cfc6b0"), lining=LINING, stone=("pearl", "d8cdb8")))),
    bird=(masks.bird, HEAD, NEAT, MASK, dict(
        white=dict(lacquer=OLD("d8d0be"), trim=OLD("c9bfa8"), gilt=OLD("b9ab8e"), beak=OLD("ded5c0", "8f7c62"), dark=("rubber", "15100d"), plume=("plume", "8f8370", "e6decd"), lining=LINING),
        cyan=dict(lacquer=("lacquer", "123f3d", "08292a"), trim=GOLD, gilt=GOLD, beak=("lacquer", "4c4349", "a39a9c"), dark=("rubber", "15100d"), plume=("plume", "0a2c2d", "1c625d"), lining=LINING),
        pink=dict(lacquer=("lacquer", "7c4350", "50242f"), trim=GOLD, gilt=GOLD, beak=("lacquer", "59434a", "bda9a4"), dark=("rubber", "15100d"), plume=("plume", "662c3d", "b0788a"), lining=LINING))),
    cat=(masks.cat, HEAD, NEAT, MASK, dict(
        white=dict(lacquer=OLD("ddd6c4"), gilt=OLD("cfc6b0"), wire=("steel", "a9a69c", "4a3020"), lining=LINING, stone=("pearl", "d8cdb8")),
        black=dict(lacquer=("lacquer", "1d1613", "0c0908"), gilt=GOLD, wire=BRASS, lining=LINING, stone=("jewel", "0f5c3d")))),
    butterfly=(masks.butterfly, HEAD, NEAT, [((0, 7.6, .42), (0, .10, 1))], dict(
        white=dict(wing=OLD("ddd6c6", "a59a86"), edge=OLD("bcb29c"), gilt=OLD("cfc6b0"), spot=OLD("9a968c", "6b6860"), ring=OLD("c9c3b4"), pupil=OLD("5e5c58", "3a3836"), lining=LINING),
        orange=dict(wing=("lacquer", "6e2a10", "1e0c07"), edge=("lacquer", "1c0d08", "0c0604"), gilt=GOLD, spot=("lacquer", "a8742c", "6a4414"), ring=("lacquer", "14484c", "0c3034"), pupil=("jewel", "4aa8a2"), lining=LINING))),
    spider=(masks.spider, HEAD, NEAT, MASK, dict(
        black=dict(lacquer=("lacquer", "2a1213", "120707"), fan=("satin", "34181a", "34181a"), web=OLD("d9ccb2"), gilt=GOLD, stone=("jewel", "8f0f18"), lining=LINING),
        white=dict(lacquer=OLD("dcd8cc"), fan=OLD("d2cdbf"), web=OLD("b5ab96"), gilt=("steel", "8c8a86", "3a2216"), stone=("jewel", "141416"), lining=LINING))),
    owl=(masks.owl, HEAD, NEAT, MASK, dict(
        white=dict(plume=("plume", "9c907c", "e9e2d3"), down=("plume", "cfc3ab", "ece5d7"), felt=("felt", "8a7d68"), ring=OLD("e3dccb"), beak=OLD("8a3a22", "d6cbb4"), lining=LINING),
        brown=dict(plume=("plume", "3c2413", "a8753f"), down=("plume", "8a5626", "cf9f5c"), felt=("felt", "4a3320"), ring=GOLD, beak=("lacquer", "3c2f24", "12100d"), lining=LINING))),
    fish=(masks.fish, HEAD, BALD | NEAT, [], dict(
        gold=dict(scales=("lacquer", "a8763c", "74301a"), brow=("lacquer", "5a2412", "3a160a"), white=OLD("ddd3ba"), dark=("lacquer", "3a160a", "1c0a05"), lip=("lacquer", "74382a", "4a1c12"), fin=("plume", "74381c", "b8904c"), lining=LINING))),
    welding=(masks.welding, HEAD, NEAT, MASK + [((0, 7.72, 0), (0, 1, 0))], dict(
        steel=dict(steel=("steel", "8c8a86", "3a2216"), inner=("steel", "2a2826", "1a1614"), glass=("glass", "0c3a1c", "3f8a58"), bolt=("steel", "a8a49c", "3a2216", .3), strap=("leather", "5a3018")))),
    sack=(masks.sack, HEAD, BALD | NEAT, [], dict(
        jute=dict(sack=("sack", "9c8660", "2c0a07"), seam=("cotton", "6a5638"), string=("sack", "7a6240", "7a6240", .5)))),
    # ---- Hats and wigs ----
    cap=(hats.cap, HEAD, NEAT, HAT(7.68, .30), dict(
        grey=dict(cloth=("tweed", "2c2d33", "64626a"), lining=("satin", "8a2c14", "8a2c14")),
        tan=dict(cloth=("tweed", "5a4630", "9c8260"), lining=("satin", "8a2c14", "8a2c14")))),
    fedora=(hats.fedora, HEAD, NEAT, HAT(7.90, .20), dict(brown=dict(felt=("felt", "4a3120"), ribbon=("satin", "141314", "141314"), lining=("satin", "3a2618", "3a2618")))),
    trilby=(hats.trilby, HEAD, NEAT, HAT(7.88, .17), dict(olive=dict(felt=("felt", "3f3b24"), ribbon=("satin", "2c2a1a", "2c2a1a"), lining=("satin", "2a2416", "2a2416")))),
    nurse=(hats.nurse, HEAD, NEAT, HAT(8.10, .24), dict(
        white=dict(linen=("cotton", "e6e1d6"), thread=("cotton", "b8b2a4"), pearl=("pearl", "efe6da")),
        stained=dict(linen=("cotton", "cfc8b6", "4a100b"), thread=("cotton", "9c927e"), pearl=("pearl", "cfc6b6")))),
    veil=(hats.veil, HEAD, NEAT, HAT(8.36, .16), dict(green=dict(band=("felt", "5e2c30"), trim=("satin", "34181a", "34181a"), cloth=("cotton", "3c5644"), leaf=("felt", "2c4028"), rose=("satin", "b5646a", "b5646a")))),
    bob=(hats.bob, HEAD, BALD | NEAT, [], dict(brown=dict(scalp=("scalp", "2c170c", "2c170c"), hair=("hair", "3a1f12", "7a4a2c")))),
    updo=(hats.updo, HEAD, BALD | NEAT, [], dict(
        blonde=dict(scalp=("scalp", "7a5a2c", "7a5a2c"), hair=("hair", "a07a42", "dfc08a")),
        red=dict(scalp=("scalp", "4a1c0e", "4a1c0e"), hair=("hair", "642310", "b5623a")),
        grey=dict(scalp=("scalp", "56504a", "56504a"), hair=("hair", "7c756c", "c9c3ba")))),
    # ---- Before the eyes ----
    glasses=(hats.glasses, HEAD, 0, [], dict(ivory=dict(frame=("lacquer", "d9ccac", "8a7a5a"), glass=("glass", "101012", "2a2a2e"), steel=STEEL))),
    goggles=(hats.goggles, HEAD, 0, [], dict(green=dict(leather=("leather", "3a2618"), strap=("leather", "1c1816"), steel=("steel", "8c8a84", "3a2216"), glass=("glass", "0c3a1c", "35804a")))),
    lamp=(hats.lamp, HEAD, 0, [], dict(brown=dict(leather=("leather", "4a2c1a"), steel=STEEL, brass=BRASS, shell=("steel", "5a3a22", "2a160c", .3), mirror=("metal", "d8d6d0"), bulb=("pearl", "f4efe2")))),
    lens=(hats.lens, HEAD, 0, [], dict(black=dict(leather=("leather", "17161a"), steel=STEEL, brass=BRASS, glass=("glass", "dfe6e4", "e6eeea", 2.4)))),
    # ---- On the body ----
    flower=(props.flower, BODY, 0, [], dict(red=dict(petal=("satin", "a01a10", "a01a10"), leaf=("felt", "4a4a1c")))),
    dynamite=(props.dynamite, BODY, 0, [], dict(red=dict(paper=("paper", "8c2620", "d9ccb0"), end=("paper", "b09a74", "b09a74"), web=("sack", "6e6248", "6e6248", .5), fuse=("cotton", "c9bfa4")))),
    # ---- What lies about ----
    party=(props.party, HEAD, NEAT, [((0, 8.42, -.38), (0, 1, 0))], dict(green=dict(paper=("paper", "e6e2d6", "1c5a34"), crepe=("paper", "174a2a", "174a2a"), foil=("metal", "b9c2cc"), string=("cotton", "d9d4c6")))),
    party_flat=(lambda: props.party(True), PROP, 0, [], dict(green=dict(paper=("paper", "d6d0c0", "1c5a34"), crepe=("paper", "174a2a", "174a2a"), foil=("metal", "b9c2cc")))),
    shoes=(props.shoes, PROP, 0, [], dict(brown=dict(upper=("polish", "2a1a12", "d9d2c0"), sole=("rubber", "3a2418"), lace=("cotton", "2a1a12"), thread=("cotton", "8a7a5e")))),
    dress=(props.dress, PROP, 0, [], dict(blue=dict(cloth=("satin", "1c3c66", "1c3c66"), trim=("satin", "16304f", "16304f"), button=("pearl", "d9dfe9"), wood=("wood", "70441f", "8f5f33"), steel=STEEL))),
    jacket=(props.jacket, PROP, 0, [], dict(tan=dict(cloth=("wool", "8c7354", "8c7354", 2.), lining=("satin", "5a3a24", "5a3a24"), trim=("felt", "3a1e14"), button=("rubber", "2c1a10"), wood=("wood", "70441f", "8f5f33"), steel=STEEL))),
    shirt=(props.shirt, PROP, 0, [], dict(cream=dict(cloth=("cotton", "cfc5a6"), button=("pearl", "e6dcc4")))),
    trousers=(props.trousers, PROP, 0, [], dict(dark=dict(cloth=("wool", "1e2a30", "1e2a30")))),
    handcuffs=(props.handcuffs, PROP, 0, [], dict(steel=dict(steel=("steel", "9a9892", "3a2216", .6), dark=("rubber", "0c0b0b")))),
    handcuffs_hung=(props.handcuffs_open, PROP, 0, [], dict(steel=dict(steel=("steel", "9a9892", "3a2216", .6), dark=("rubber", "0c0b0b")))),
    suitcase=(props.suitcase, PROP, 0, [], dict(
        yellow=dict(shell=("leather", "93814f"), trim=("leather", "5c351c"), lining=("satin", "8a7450", "8a7450"), metal=("steel", "b0a48a", "3a2216", .3), thread=("cotton", "d9c790")),
        grey=dict(shell=("leather", "8a8276"), trim=("leather", "4a3626"), lining=("satin", "6a5c50", "6a5c50"), metal=STEEL, thread=("cotton", "c9bfae")))),
    suitcase_open=(lambda: props.suitcase(True), PROP, 0, [], dict(
        yellow=dict(shell=("leather", "93814f"), trim=("leather", "5c351c"), lining=("satin", "8a7450", "8a7450"), metal=("steel", "b0a48a", "3a2216", .3), thread=("cotton", "d9c790")),
        grey=dict(shell=("leather", "8a8276"), trim=("leather", "4a3626"), lining=("satin", "6a5c50", "6a5c50"), metal=STEEL, thread=("cotton", "c9bfae")))),
    mannequin=(props.mannequin, PROP, 0, [], dict(grey=dict(cloth=("knit", "7c7874", "7c7874", .5), seam=("cotton", "4c4844"), wood=("wood", "3c2216", "50301e"), wire=("steel", "6a6662", "3a2216")))),
    dummy=(props.dummy, PROP, 0, [], dict(canvas=dict(cloth=("sack", "8c7c62", "8c7c62", .45), seam=("cotton", "6e5a3c"), wood=("wood", "4a2c1a", "63402a")))),
)


def merged(name, solids):
    """One piece of each stuff, as far as its points can be counted in 16 bits. A solid may know its unit."""
    by = {}
    for unit_, s in solids:
        assert np.isfinite(s.p).all(), (name, s.slot)
        if not hasattr(s, "paint"):
            s.paint = np.zeros(len(s.p))
        if (rows := len(s.uv) - len(s.p)) > 0:                             # what was turned has its seam twice in its map
            s.uv = s.uv.reshape(rows, -1, 2)[:, :-1].reshape(-1, 2)
        assert len(s.uv) == len(s.p) == len(s.paint) and s.f.max() < len(s.p), (name, s.slot)
        by.setdefault(s.slot, []).append((unit_, s))
    out = []
    for slot, group in by.items():
        parts, n = [[]], 0
        for s in group:
            if n + len(s[1].p) > 60000:
                parts.append([])
                n = 0
            parts[-1].append(s)
            n += len(s[1].p)
        for g in parts:
            at = np.cumsum([0] + [len(s.p) for _, s in g])
            out.append((slot, np.concatenate([s.p for _, s in g]), np.concatenate([s.uv for _, s in g]), np.concatenate([s.f + k for (_, s), k in zip(g, at)]),
                        np.concatenate([s.paint for _, s in g]), np.concatenate([np.full(len(s.p), u) for u, s in g])))
    return out


def make(name):
    made, worn, *_ = THINGS[name]
    if worn != BODY:
        solids = made()
        hair = None
        if isinstance(solids, tuple):
            solids, hair = solids
        return name, [(merged(name, [(0, s) for s in solids]), [])], hair
    from director.fit import Skin, tidy
    from director.jack_rig import Rig
    rig, fits = Rig("local-assets/jack.bin"), []
    for sex in "mf":
        units, skin = made(sex), Skin(rig, sex == "f")
        w = tidy(skin.at(np.array([c for _, c, _ in units]), "trunk"))
        fits.append((merged(name, [(i, s) for i, (solids, _, _) in enumerate(units) for s in solids]), [(c, n, w_) for (_, c, n), w_ in zip(units, w)]))
    return name, fits, None


def packed(done):
    from director.fit import SHARE, Packet, put_hair
    k = Packet()
    k.put(len(THINGS))
    for name, (_, worn, hides, press, colours) in THINGS.items():
        fits, hair = done[name]
        slots = sorted({p[0] for pieces, _ in fits for p in pieces} | ({"hair"} if hair else set()))
        k.text(name, 16)
        k.put(worn, hides, len(press))
        for at, n in press:
            k.real(*at, *unit(np.array(n, float)))
        k.put(len(slots), len(colours))
        for colour, stuff in colours.items():
            assert set(stuff) == set(slots), (name, colour, set(stuff) ^ set(slots))
            k.text(colour, 12)
            for s in slots:
                kind, a, *more = stuff[s]
                k.put(KINDS.index(kind))
                k.real(*number(a), *number(more[0] if more else a), more[1] if len(more) > 1 else 1.)
        k.put(slots.index("hair") if hair else 0)
        put_hair(k, *(hair or ((), ())))
        k.put(len(fits))
        for pieces, units in fits:
            k.put(len(units))
            for c, n, w in units:
                bones = np.flatnonzero(w > 0)
                k.real(*c, *n)
                k.put(len(bones), *([v] for v in bones), *([int(v)] for v in np.rint(w[bones] * SHARE)))
            k.put(len(pieces))
            for slot, p, uv, f, paint, u in pieces:
                k.put(slots.index(slot), len(p), len(f) & 0xffff, len(f) >> 16)
                k.line(p * FINE)
                k.line(uv * 1000)
                k.line(f)
                k.line(np.rint(paint * 255)[:, None])
                if units:
                    k.line(u[:, None])
    return b"SST2" + k.bytes()[4:]


def main():
    kept = Path("build/cache/things.pickle")
    face([0.], [7.])                                                       # once, before there are many of us
    names = sys.argv[1:] or list(THINGS)
    done = pickle.loads(kept.read_bytes()) if kept.exists() else {}
    with ProcessPoolExecutor(4) as pool:
        for name, *what in pool.map(make, [n for n in THINGS if n in names or n not in done]):
            done[name] = what
            print(f"{name}: {sum(len(p[3]) for p in what[0][0][0])} triangles", flush=True)
    kept.write_bytes(pickle.dumps(done))
    data = packed(done)
    Path("local-assets/things.bin").write_bytes(data)
    small = lzma.compress(data, preset=9 | lzma.PRESET_EXTREME)
    Path("assets/things.bin.xz").write_bytes(small)
    print(f"assets/things.bin.xz: {len(small) / 1e6:.2f} MB")


if __name__ == "__main__":
    main()
