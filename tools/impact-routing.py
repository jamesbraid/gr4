#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.11"
# ///
"""Regenerate the IMPACT token-routing tables from the shipped microcode images.

Reads the six host-interface images (hq3*.bin and their hq3*.u listings) and the six
geometry-engine programs (mgras_ge*.hex and .u) from root/usr/gfx/ucode, which is kept out
of this repository, and writes four TSV files:

  devices/hq3/token-routing.tsv    one row per host token 0x00 to 0x100
  devices/hq3/vertex-vectors.tsv   every word that loads the vertex, colour and third token vector
  devices/ge11/re-window-loads.tsv every address-register load of an output-window address
  devices/ge11/re-window-by-module.tsv the same, grouped by engine-program module

Usage: tools/impact-routing.py [--root DIR] [--out DIR] [--only TABLES] [--check]

--check writes nothing and fails when a committed table differs from the regenerated one.
The program-word forms are inferred (the host-interface instruction set is not documented);
the pages that read these tables say so: devices/hq3/token-routing.md,
devices/ge11/vertex-token-path.md and devices/ge11/ge-to-re-stream.md.
"""
import argparse
import os
import re
import struct
import sys
import tomllib
from collections import defaultdict

IMAGES = [  # host-interface image, geometry-engine program; the first is the Octane and Origin one
    ('hq3_revB_HQ4', 'mgras_ge_revB_HQ4'), ('hq3_revB_HQ4_DB', 'mgras_ge_revB_HQ4_DB'),
    ('hq3_revB', 'mgras_ge_revB'), ('hq3_revB_DB', 'mgras_ge_revB_DB'),
    ('hq3', 'mgras_ge'), ('hq3_DB', 'mgras_ge_DB'),
]
GE_MAX_END = 0xe800                 # first unused engine address (the images fill it with 0xBAADCAFE)
HERE = os.path.dirname(os.path.abspath(__file__))


def hq_load(root, name):
    d = open(f'{root}/usr/gfx/ucode/{name}.bin', 'rb').read()
    words = [w & 0xffffff for w in struct.unpack('>%dI' % (len(d) // 4), d)]
    u = open(f'{root}/usr/gfx/ucode/MGRAS/{name}.u', 'rb').read()
    h = struct.unpack('>11I', u[:44])
    names = [n.decode('latin-1').rsplit('/', 1)[-1].rsplit('.', 1)[0]
             for n in u[h[9]:h[9] + h[10]].split(b'\0') if n]
    lines = {}
    for off in range(h[5], h[7] - 7, 8):
        addr, _line, fi = struct.unpack_from('>IHH', u, off)
        lines[addr] = names[fi]
    mod, cur = {}, '?'
    for a in range(len(words)):
        cur = lines.get(a, cur)
        mod[a] = cur
    return words, mod


class GE:
    """One geometry-engine program: the 72-bit words, the 256-bit decoded records and the module of each address."""

    def __init__(self, root, name):
        base = f'{root}/usr/gfx/ucode/MG/{name}'
        self.w = {}
        for line in open(base + '.hex'):
            f = line.split()
            if len(f) == 2:
                self.w[int(f[0], 16)] = int(f[1], 16)
        b = open(base + '.u', 'rb').read()
        h = struct.unpack('>11I', b[:44])
        self.rec, o = {}, h[3]
        while o < h[3] + h[4]:
            ba, bl = struct.unpack('>II', b[o:o + 8])
            o += 8
            for i in range(bl // 32):
                self.rec[ba // 32 + i] = int.from_bytes(b[o + 32 * i:o + 32 * i + 32], 'big')
            o += bl
        offs = struct.unpack('>%dH' % (h[8] // 2), b[h[7]:h[7] + h[8]])
        files = [b[h[9] + x:b.index(b'\0', h[9] + x)].decode().rsplit('/', 1)[-1].rsplit('.', 1)[0] for x in offs]
        lines = {}
        for i in range(h[6] // 8):
            ia, _ln, fi = struct.unpack('>IHH', b[h[5] + 8 * i:h[5] + 8 * i + 8])
            lines.setdefault(ia, files[fi])
        self.mod, cur = {}, '?'
        for a in sorted(self.w):
            cur = lines.get(a, cur)
            self.mod[a] = cur

    def imm(self, a):
        return self.rec[a] >> 224

    def is_load(self, a):
        """An address-register load: form-14 or form-15 word with the record's r219 field set (inferred)."""
        r = self.rec[a]
        return (r >> 218) & 3 != 0 and ((self.w[a] >> 67) & 15) in (14, 15) and ((r >> 177) & 31) == 0x1e


def hq3h_tokens(path):
    tok = {}
    for m in re.finditer(r'#define HQ_TOK_(\w+)\s+0x([0-9A-Fa-f]+)\s*(?:/\*\s*(?:(\d+) bytes[^:*]*:?\s*)?([^*]*?)\s*\*/)?',
                         open(path).read()):
        name, val, size = m.group(1), int(m.group(2), 16), m.group(3)
        old = tok.get(val)
        if old is None or (old[1] is None and size is not None):
            tok[val] = (name, int(size) if size is not None else None)
    return tok


def jump_kind(w):
    """(kind, target) for a program word: jmp, ret, cjmp (conditional) or None."""
    op, b1 = w >> 16, (w >> 8) & 0xff
    if not 0x80 <= op <= 0xbf:
        return None, 0
    if op == 0x83 and b1 >> 5 == 5:
        return 'ret', 0
    if op == 0x83 and b1 >> 5 == 4:
        return 'jmp', w & 0x1fff
    return 'cjmp', w & 0x1fff


def mov(w):
    if 0xc0 <= w >> 16 <= 0xdf:
        b1 = (w >> 8) & 0xff
        return w >> 16 & 31, b1 >> 3, b1 & 7, w & 0xff
    return None


def walk(words, start, first=(), stop_ge=True):
    """Follow one handler from START (after the words in FIRST): through unconditional jumps, past
    conditional ones, to the first engine address, op20, op6c, op6d or return. One delay word follows every
    jump (inferred). The last item is True when a backward conditional jump (a loop) was passed."""
    ops, cond, pc, steps, loop, pending = list(first), [], start, 0, False, None
    for _pc, w in ops:
        if w >> 16 in (0x5a, 0x59, 0x5f) and 0x30 <= (w & 0xffff) < GE_MAX_END and stop_ge:
            return ops, cond, loop
    seen = set()
    while steps < 300 and pc < len(words):
        steps += 1
        w = words[pc]
        ops.append((pc, w))
        if pending is not None:
            pc, pending = pending, None
            continue
        if pc in seen:
            break
        seen.add(pc)
        kind, tgt = jump_kind(w)
        if w >> 16 in (0x20, 0x6c, 0x6d) or kind == 'ret':
            break
        if w >> 16 in (0x5a, 0x59, 0x5f) and 0x30 <= (w & 0xffff) < GE_MAX_END and stop_ge:
            break
        if kind == 'jmp':
            if tgt in (pc, 0x8c2, 0x8c6):
                break
            pending = tgt
            pc += 1
            continue
        if kind == 'cjmp':
            cond.append(tgt)
            loop = loop or tgt <= pc
        pc += 1
    return ops, cond, loop


def compress(items):
    out = []
    for it in items:
        if out and out[-1][0] == it:
            out[-1][1] += 1
        else:
            out.append([it, 1])
    return ' '.join(i if n == 1 else f'{i}*{n}' for i, n in out)


def summarize(ops):
    """Words moved to the engine input (unit d5, port 0), their sources, other d5 moves and the engine addresses."""
    fwd, blk, src, tagged, units, ge = 0, False, [], [], set(), []
    for pc, w in ops:
        m = mov(w)
        if m:
            s, unit, sub, lo = m
            units.add(f'd{unit}')
            if unit == 5 and sub == 0 and lo == 1:
                fwd += 1
                src.append(f'r{s}')
            elif unit == 5 and sub == 0 and lo == 8:
                blk = True
                src.append(f'r{s}[blk]')
            elif unit == 5:
                tagged.append(f'r{s}>d5.{sub}:{lo:02x}')
        op = w >> 16
        if op in (0x5a, 0x59, 0x5f) and 0x30 <= (w & 0xffff) < GE_MAX_END:
            ge.append(w & 0xffff)
    return fwd, blk, compress(src), compress(tagged), units, ge


def trace_token(words, mod, t):
    pc = 2 * t
    w0, w1 = words[pc], words[pc + 1]
    k0, tg = jump_kind(w0)
    if k0 == 'jmp' and tg == pc and jump_kind(w1) == ('jmp', pc + 1):
        return {'class': 'halt', 'slot': (w0, w1)}
    first = [(pc, w0), (pc + 1, w1)]
    if k0 == 'jmp':
        ops, cond, loop = walk(words, tg, first)
        handler = tg
    else:
        ops, cond, handler, loop = first, [], pc, False
    fwd, blk, src, tagged, units, ge = summarize(ops)
    alt = set()
    for c in cond[:6]:
        alt.update(summarize(walk(words, c)[0])[5])
    return {'slot': (w0, w1), 'handler': handler, 'mod': mod.get(handler, '?'), 'fwd': fwd, 'blk': blk,
            'src': src, 'tagged': tagged, 'units': sorted(units, key=lambda u: int(u[1:])), 'ge': ge,
            'alt': sorted(alt - set(ge)), 'cond': len(cond), 'loop': loop, 'class': None}


def re_names(path):
    """RE register number -> name, from the raster-engine register file (offset = 0xe000 + register)."""
    t = tomllib.load(open(path, 'rb'))
    return {r['offset'] & 0x1ff: n for n, r in t['registers'].items() if 'offset' in r}


def window_by_module(ge):
    """module -> set of output-window values its words load into address registers."""
    by = defaultdict(set)
    for a in sorted(ge.w):
        if ge.is_load(a):
            v = ge.imm(a)
            if 0xffff0000 <= v < 0xfffff000:
                by[ge.mod[a]].add(v)
    return by


def build_routing(root):
    toks = hq3h_tokens(f'{HERE}/../devices/hq3/HQ3.h')
    imgs = [(hq_load(root, h), GE(root, g)) for h, g in IMAGES]
    (words, mod), ge = imgs[0]
    wmod = window_by_module(ge)
    rows = [['token', 'name', 'payload_bytes', 'slot_word0', 'slot_word1', 'class', 'handler', 'hq_module', 'fwd_words',
             'fwd_sources', 'fwd_tagged', 'payload_match', 'dest_units', 'ge_addr', 'ge_module', 'ge_module_windows',
             'alt_ge_addrs', 'cond_jumps', 'images_agree']]

    def signature(img, ge2, t):
        r = trace_token(img[0], img[1], t)
        if r['class'] == 'halt':
            return ('halt',)
        ga = r['ge'][0] if r['ge'] else None
        return (r['mod'], r['fwd'], ge2.mod.get(ga, '') if ga is not None else '')

    def agreeing(t):
        sig = signature(imgs[0][0], imgs[0][1], t)
        return str(sum(1 for img, g2 in imgs if signature(img, g2, t) == sig))

    for t in range(0x101):
        r = trace_token(words, mod, t)
        name, size = toks.get(t, ('', None))
        row = ['0x%02x' % t, name.lower(), '' if size is None else str(size), '%06x' % r['slot'][0], '%06x' % r['slot'][1]]
        if r['class'] == 'halt':
            row += ['halt'] + [''] * 12 + [agreeing(t)]
            rows.append(row)
            continue
        if t in (0x00, 0x02):  # the slot is not what runs: see the vertex-vector page
            row += ['vector'] + [''] * 12 + [agreeing(t)]
            rows.append(row)
            continue
        ga = r['ge'][0] if r['ge'] else None
        if r['slot'][0] >> 16 == 0x20:
            cls = 'return'
        elif r['fwd'] or r['blk'] or r['tagged'] or ga is not None:
            cls = 'ge'
        else:
            cls = 'hq'
        gmod = ge.mod.get(ga, '') if ga is not None else ''
        match = ''
        if size is not None and not r['blk'] and not r['loop']:
            match = 'yes' if r['fwd'] * 4 == size else 'no'
        row += [cls, '0x%03x' % r['handler'], r['mod'],
                '%d%s%s' % (r['fwd'], '+blk' if r['blk'] else '', '+loop' if r['loop'] else ''),
                r['src'], r['tagged'], match, ' '.join(r['units']), '0x%04x' % ga if ga is not None else '', gmod,
                str(len(wmod.get(gmod, ()))) if gmod else '',
                ' '.join('0x%04x' % x for x in r['alt']), str(r['cond']), agreeing(t)]
        rows.append(row)
    return rows


def classify_vector_target(words, tgt):
    ops, _c, _l = walk(words, tgt, stop_ge=False)
    tags = []
    for pc, w in ops:
        m = mov(w)
        if m and m[1] in (5, 12):
            tags.append('r%d>d%d.%d:%02x' % (m[0], m[1], m[2], m[3]))
        if w >> 16 in (0x5a, 0x59) and 0x30 <= (w & 0xffff) < GE_MAX_END:
            tags.append('ge:%04x' % (w & 0xffff))
    return ' '.join(tags)


def build_vectors(root):
    words, mod = hq_load(root, IMAGES[0][0])
    rows = [['setter', 'setter_module', 'op', 'target', 'target_module', 'target_actions']]
    for a in range(0x200, len(words)):
        if words[a] >> 16 in (0x52, 0x53, 0x54):
            tgt = words[a] & 0xffff
            rows.append(['0x%03x' % a, mod.get(a, '?'), 'op%02x' % (words[a] >> 16), '0x%03x' % tgt,
                         mod.get(tgt, '?'), classify_vector_target(words, tgt) if tgt < len(words) else ''])
    for a in range(0, 0x200):
        if words[a] >> 16 in (0x52, 0x53, 0x54):
            tgt = words[a] & 0xffff
            rows.append(['0x%03x' % a, mod.get(a, '?'), 'op%02x' % (words[a] >> 16), '0x%03x' % tgt,
                         mod.get(tgt, '?'), classify_vector_target(words, tgt)])
    rows[1:] = sorted(rows[1:], key=lambda r: int(r[0], 16))
    return rows


def build_window(root):
    names = re_names(f'{HERE}/../devices/re4/registers.toml')
    ge = GE(root, IMAGES[0][1])
    by = defaultdict(list)
    for a in sorted(ge.w):
        if ge.is_load(a):
            v = ge.imm(a)
            if v >= 0xfffe0000 and v < 0xfffff000:
                by[v].append(a)
    rows = [['value', 'low16', 'prefix', 'register', 're_register', 'loads', 'modules', 'first_address']]
    for v in sorted(by):
        a16 = v & 0xffff
        pre = a16 & 0xfe00 if a16 >= 0x6800 else a16
        reg = a16 & 0x1ff if a16 >= 0x6800 else None
        mods = sorted({ge.mod[x] for x in by[v]})
        rows.append(['0x%08x' % v, '0x%04x' % a16, '0x%04x' % pre, '' if reg is None else '0x%03x' % reg,
                     names.get(reg, '') if reg is not None else '', str(len(by[v])), ','.join(mods),
                     '0x%04x' % by[v][0]])
    return rows


def build_modules(root):
    names = re_names(f'{HERE}/../devices/re4/registers.toml')
    ge = GE(root, IMAGES[0][1])
    wmod = window_by_module(ge)
    rows = [['module', 'window_values', 'registers_named']]
    for m in sorted(wmod):
        regs = []
        for v in sorted(wmod[m]):
            a16 = v & 0xffff
            regs.append('%04x' % a16 + ('=' + names[a16 & 0x1ff] if 0x6800 <= a16 < 0x8000 and (a16 & 0x1ff) in names else ''))
        rows.append([m, str(len(wmod[m])), ';'.join(regs)])
    return rows


def tsv(rows):
    return ''.join('\t'.join(r) + '\n' for r in rows)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--root', default=f'{HERE}/../root')
    ap.add_argument('--out', default=f'{HERE}/..')
    ap.add_argument('--only', help='comma list of tables: routing, vectors, window, modules (default: all)')
    ap.add_argument('--check', action='store_true')
    a = ap.parse_args()
    makers = {
        'routing': ('devices/hq3/token-routing.tsv', lambda: build_routing(a.root)),
        'vectors': ('devices/hq3/vertex-vectors.tsv', lambda: build_vectors(a.root)),
        'window': ('devices/ge11/re-window-loads.tsv', lambda: build_window(a.root)),
        'modules': ('devices/ge11/re-window-by-module.tsv', lambda: build_modules(a.root)),
    }
    want = a.only.split(',') if a.only else list(makers)
    bad = 0
    for key in want:
        rel, make = makers[key]
        text = tsv(make())
        path = os.path.join(a.out, rel)
        if a.check:
            if not os.path.exists(path) or open(path).read() != text:
                print('stale:', rel, file=sys.stderr)
                bad = 1
        else:
            with open(path, 'w') as f:
                f.write(text)
            print('wrote', rel, text.count('\n') - 1, 'rows')
    return bad


if __name__ == '__main__':
    sys.exit(main())
