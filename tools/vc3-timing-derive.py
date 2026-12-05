#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.9"
# ///
"""Derive display timing from the VC3 line and frame tables of a built-in record.

Reads mgras_timing.o (a binary kept out of this repository) and prints, per record, the
parameters the tables encode: pixel counts, porches and sync widths. It prints no table
contents. `--self-test` checks record 0 of the 1RSS set against the numbers in
software/kernel/timing-readback-and-derivation.md.
"""
import argparse, struct, sys

A = ['VIS_LN', 'HPOS', 'CSYNC', 'UPDATE_EN', 'TRQ', 'VBLANK_PP', 'HBLANK_PP']      # first halfword bits 0..6
B = ['LDTOPSCAN', 'DAC_TRISYNC', 'HSYNC', 'VSYNC', 'ODDFIELD', 'EOF', 'VPOS']       # second halfword bits 8..14
C = ['VINT', 'VSTAT', 'LEFT_LKOUT', 'HDRIVE', 'VDRIVE', 'FRAME_LOCK', 'MCO_VSYNC']  # second halfword bits 0..6


def sections(d):
    shoff, = struct.unpack('>Q', d[0x28:0x30])
    ent, num, strx = struct.unpack('>HHH', d[0x3a:0x40])
    secs = []
    for i in range(num):
        n, t, f, a, o, s = struct.unpack('>IIQQQQ', d[shoff + i * ent:shoff + i * ent + 40])
        secs.append((n, o, s))
    so = secs[strx][1]
    return {d[so + n:d.index(b'\0', so + n)].decode(): (o, s) for n, o, s in secs}


def entries(seq, addr):
    i, out = addr, []
    while True:
        h = seq[i]
        if h & 0x80:
            out.append((h >> 8 & 0x7f, h & 0x7f, None, None))
            i += 1
            if h & 0x8000:
                return out, i
        else:
            g = seq[i + 1]
            out.append((h >> 8 & 0x7f, h & 0x7f, g >> 8 & 0x7f, g & 0x7f))
            i += 2
            if h & g & 0x8000:
                return out, i


def lines(ft, ls):
    """Yield (clocks, {signal: [(clock, level)]}, level-at-start) per line, replaying one frame first."""
    pairs = []
    for i in range(0, len(ft) - 1, 2):
        if not ft[i + 1]:
            break                                # a zero repeat count ends the table
        pairs.append((ft[i], ft[i + 1]))
    cur, out = {}, []
    for rec in (False, True):
        for a, n in pairs:
            ents, end = entries(ls, a)
            assert ls[end] == a, 'sequence tail is not its own address'
            for _ in range(n):
                t, tr, init = 0, {}, dict(cur)
                for dur, aa, bb, cc in ents:
                    for names, val in ((A, aa), (B, bb), (C, cc)):
                        if val is None:
                            continue
                        for k, nm in enumerate(names):
                            v = val >> k & 1
                            if cur.get(nm) != v:
                                tr.setdefault(nm, []).append((t, v))
                                cur[nm] = v
                    t += dur
                if rec:
                    out.append((t, tr, init))
    return out


def derive(ft, ls):
    L = lines(ft, ls)
    clocks = {l[0] for l in L}
    assert len(clocks) == 1, 'unequal line lengths'
    end = lambda l, s: l[1][s][-1][1] if s in l[1] else l[2][s]
    vs = [i for i, l in enumerate(L) if end(l, 'VSYNC') == 0]
    act = [i for i, l in enumerate(L) if end(l, 'VBLANK_PP') == 1]
    m = L[act[len(act) // 2]]
    hs = dict((v, t) for t, v in m[1]['HSYNC'])
    hb = dict((v, t) for t, v in m[1]['HBLANK_PP'])
    ppl = 2 * clocks.pop()
    # The pixel-side blank window runs `lead` clocks ahead of the monitor-side sync, where lead is the
    # clock of the sync edge; so back porch = blank end minus sync width, front porch = line end minus blank start.
    sync = 2 * (hs[1] - hs[0])
    bp, active = 2 * (hb[1] - (hs[1] - hs[0])), 2 * (hb[0] - hb[1])
    lead = hs[0]
    return dict(pixels_per_line=ppl, h_active=active, h_sync=sync, h_back=bp, h_front=ppl - active - sync - bp,
                lead_clocks=lead, lines=len(L), v_sync=len(vs), v_back=act[0] - vs[-1] - 1,
                v_active=len(act), v_front=len(L) - act[-1] - 1, first_sync_line=vs[0],
                frame_clocks=len(L) * ppl // 2)


def records(path, rss):
    d = open(path, 'rb').read()
    o, s = sections(d)['.data']
    data = d[o:o + s]
    tab = 0x1a00 if rss == 1 else 0x1a20
    for p in struct.unpack('>4Q', data[tab:tab + 32]):
        r = data[p:p + 136]
        fp, = struct.unpack('>Q', r[0x18:0x20]); fn, = struct.unpack('>I', r[0x20:0x24])
        lp, = struct.unpack('>Q', r[0x28:0x30]); ln, = struct.unpack('>I', r[0x30:0x34])
        w, h, hz, mhz = struct.unpack('>4I', r[4:20])
        yield (w, h, hz, mhz,
               struct.unpack('>%dH' % fn, data[fp:fp + 2 * fn]),
               struct.unpack('>%dH' % ln, data[lp:lp + 2 * ln]))


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('object', help='mgras_timing.o from an IP27boot or IP30boot mgras.a')
    ap.add_argument('--rss', type=int, choices=(1, 2), default=1)
    ap.add_argument('--self-test', action='store_true')
    a = ap.parse_args()
    for i, (w, h, hz, mhz, ft, ls) in enumerate(records(a.object, a.rss)):
        r = derive(ft, ls)
        print('record %d: %dx%d %d Hz, clock byte %d MHz' % (i, w, h, hz, mhz), r)
        if a.self_test and i == 0 and a.rss == 1:
            want = dict(pixels_per_line=1680, h_active=1280, h_sync=120, h_back=240, h_front=40, lines=1065,
                        v_sync=3, v_back=35, v_active=1024, v_front=3, frame_clocks=894600)
            bad = {k: (r[k], v) for k, v in want.items() if r[k] != v}
            sys.exit('self-test failed: %s' % bad if bad else None)
    if a.self_test:
        print('self-test ok')


main()
