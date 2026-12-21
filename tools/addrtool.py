#!/usr/bin/env python3
"""Finds the address of a known Alpha Sapphire address in another game.

The code of the games is the same program built again, so a function keeps its bytes except
for the branch offsets and the addresses stored in the literal pools. This tool hides those
words (the way a signature does), finds the same function in the other game, and then checks
the answer against the addresses already written in the headers.

Usage:
  python tools/addrtool.py <reference folder> <target folder> <target game> [--list FILE]

  reference folder  folder written by ctrscope for Alpha Sapphire (main.map, main.bin)
  target folder     folder written by ctrscope for the game to search
  target game       "or" (checked against the Omega Ruby shift), or "x" / "y" (checked
                    against the X/Y value already in the headers)
  --list FILE       write one line per address: reference, found, expected, status, method

Code addresses are found by the bytes of their function. An address inside a function is
the start of the function found, plus the same offset. A data address is found through the
code that loads it from a literal pool. Addresses of the on-demand modules are not handled.
"""
import argparse
import bisect
import collections
import os
import re
import sys

import numpy as np

TEXT_LO = 0x100000
ADDRESS_LIKE = (0x00100000, 0x0A000000)
MASK64 = (1 << 64) - 1
MUL = 0x100000001B3
RUBY_FIRST, RUBY_SECOND, RUBY_END = 0x003D1D58, 0x003E98D4, 0x0057A000


class Image(object):
    """The main program of one game, as written by ctrscope."""

    def __init__(self, folder, module="main"):
        self.segs = []
        self.funcs = set()
        self.vtables = {}      # mangled class name -> address
        self.names = {}        # address -> name
        self.base = TEXT_LO
        blob = open(os.path.join(folder, module + ".bin"), "rb").read()
        for line in open(os.path.join(folder, module + ".map")):
            r = line.rstrip("\n").split("\t")
            if r[0] == "module":
                self.base = int(r[2], 16)
            elif r[0] == "vtable":
                self.vtables[r[5]] = int(r[1], 16)
            elif r[0] == "name":
                self.names[int(r[1], 16)] = r[4]
            if r[0] == "seg":
                start, end, kind = int(r[2], 16), int(r[3], 16), r[4]
                off, size = int(r[7]), int(r[8])
                data = blob[off:off + size].ljust(end - start, b"\0")
                self.segs.append((start, end, kind, data))
            elif r[0] == "func":
                self.funcs.add(int(r[1], 16) & ~1)
            elif r[0] == "name" and r[3] == "f":
                self.funcs.add(int(r[1], 16) & ~1)
        code = [s for s in self.segs if s[2] == "CODE"][0]
        self.text_start = code[0]
        self.text_end = code[1]
        self.words = np.frombuffer(code[3], dtype="<u4")
        self.norm = normalise(self.words)
        self.loose = normalise_loose(self.words)
        self.starts = sorted(f for f in self.funcs if self.text_start <= f < self.text_end)
        self._windows = {}

    def word_at(self, address):
        for start, end, _kind, data in self.segs:
            if start <= address < end:
                o = address - start
                return int.from_bytes(data[o:o + 4], "little")
        return None

    def window_index(self, length, loose=False):
        """Sorted hashes of every window of `length` normalised words, with their positions."""
        key = (length, loose)
        if key not in self._windows:
            h = window_hash(self.loose if loose else self.norm, length)
            order = np.argsort(h, kind="stable")
            self._windows[key] = (h[order], order)
        return self._windows[key]

    def find(self, hashed, length, loose=False):
        hs, order = self.window_index(length, loose)
        lo = np.searchsorted(hs, np.uint64(hashed), "left")
        hi = np.searchsorted(hs, np.uint64(hashed), "right")
        return sorted(int(p) for p in order[lo:hi])


def normalise(words):
    """Hides the words that change when the code moves: branch offsets and addresses."""
    w = words.astype(np.uint64)
    branch = ((w >> 25) & 7) == 5
    address = (w >= ADDRESS_LIKE[0]) & (w < ADDRESS_LIKE[1])
    return np.where(branch, w & 0xFF000000, np.where(address, 0xAAAA, w)).astype(np.uint64)


def normalise_loose(words):
    """Also hides the offsets of loads and stores and the immediates of data processing.

    A function that only changed a field offset of a structure looks the same.
    """
    w = normalise(words)
    raw = words.astype(np.uint64)
    keep = w != raw  # words already hidden by the strict rule stay as they are
    transfer = (((raw >> 26) & 3) == 1) & (((raw >> 25) & 1) == 0)
    immediate = ((raw >> 25) & 7) == 1
    loose = np.where(transfer, raw & 0xFFFFF000, np.where(immediate, raw & 0xFFFFFF00, w))
    return np.where(keep, w, loose).astype(np.uint64)


def window_hash(norm, length):
    n = len(norm) - length + 1
    h = np.zeros(n, dtype=np.uint64)
    with np.errstate(over="ignore"):
        for j in range(length):
            h = h * np.uint64(MUL) + norm[j:j + n]
    return h


def hash_of(norm, pos, length):
    h = 0
    for j in range(length):
        h = (h * MUL + int(norm[pos + j])) & MASK64
    return h


def ruby_address(a):
    if RUBY_FIRST <= a < RUBY_END:
        return a + (4 if a < RUBY_SECOND else 8)
    return a


def read_addresses(root):
    """Every GAME_ADDRESS(x, y, omega_ruby, alpha_sapphire) of the sources.

    Gives (file, line, x, y, omega_ruby, alpha_sapphire) for the calls whose four values are
    numbers.
    """
    number = r"(0x[0-9A-Fa-f]+|0)"
    pat = re.compile(r"GAME_ADDRESS\(\s*%s\s*,\s*%s\s*,\s*%s\s*,\s*%s\s*\)" % ((number,) * 4))
    found = []
    for base in ("lib", "overlay", "tests"):
        for d, _dirs, files in os.walk(os.path.join(root, base)):
            for f in files:
                if not f.endswith((".h", ".cc", ".inc")):
                    continue
                p = os.path.join(d, f)
                text = open(p, encoding="utf-8", errors="replace").read()
                for m in pat.finditer(re.sub(r"\s*\n\s*", " ", text)):
                    values = [int(m.group(i), 16) for i in range(1, 5)]
                    found.append((os.path.relpath(p, root), 0) + tuple(values))
    return found


class Matcher(object):
    def __init__(self, ref, target):
        self.ref, self.tgt = ref, target
        self.func_to = {}      # reference function start -> target function start
        self.method = {}

    def function_length(self, start):
        i = bisect.bisect_right(self.ref.starts, start)
        end = self.ref.starts[i] if i < len(self.ref.starts) else self.ref.text_end
        return (end - start) // 4

    def candidates(self, start):
        """Target positions with the same hidden words as the start of this function."""
        pos = (start - self.ref.text_start) // 4
        full = self.function_length(start)
        for length in (min(full, 16), 8, 6):
            if length < 4 or length > full:
                continue
            h = hash_of(self.ref.norm, pos, length)
            found = self.tgt.find(h, length)
            if found:
                # Several candidates: a longer window of the same function tells them apart.
                for longer in (24, 32, 48, 64, 96):
                    if len(found) == 1 or longer > full:
                        break
                    keep = set(self.tgt.find(hash_of(self.ref.norm, pos, longer), longer))
                    narrowed = [p for p in found if p in keep]
                    if narrowed:
                        found = narrowed
                return [self.tgt.text_start + 4 * p for p in found], length
        return [], 0

    def first_pass(self):
        pending = {}
        for s in self.ref.starts:
            found, length = self.candidates(s)
            if len(found) == 1:
                self.func_to[s] = found[0]
                self.method[s] = "unique" if length >= 12 else "unique-short"
            elif found:
                pending[s] = found
        # Keep only matches that agree with a neighbour: a wrong match breaks the pattern.
        keys = sorted(self.func_to)
        deltas = [self.func_to[k] - k for k in keys]
        for i, k in enumerate(keys):
            if self.method[k] == "unique":
                continue  # 12 words or more that exist once in the whole game: no doubt
            ok = (i > 0 and deltas[i] == deltas[i - 1]) or (i + 1 < len(keys) and deltas[i] == deltas[i + 1])
            if not ok:
                del self.func_to[k]
                del self.method[k]
        return pending

    def anchors(self, start):
        keys = sorted(self.func_to)
        i = bisect.bisect_left(keys, start)
        below = keys[i - 1] if i > 0 else None
        above = keys[i] if i < len(keys) else None
        if above == start:
            above = keys[i + 1] if i + 1 < len(keys) else None
        return below, above

    def second_pass(self, pending, wanted):
        """Decides the functions with several candidates, or none, from their neighbours."""
        for s in sorted(wanted):
            if s in self.func_to:
                continue
            below, above = self.anchors(s)
            d_lo = self.func_to[below] - below if below is not None else None
            d_hi = self.func_to[above] - above if above is not None else None
            if d_lo is None or d_hi is None:
                continue
            cands = pending.get(s) or self.candidates(s)[0]
            lo, hi = sorted((s + d_lo, s + d_hi))
            inside = [c for c in cands if lo <= c <= hi]
            if len(inside) == 1:
                self.func_to[s] = inside[0]
                self.method[s] = "between" if d_lo != d_hi else "delta"
            elif not cands and d_lo == d_hi:
                t = s + d_lo
                n = min(self.function_length(s), 6)
                a = (s - self.ref.text_start) // 4
                b = (t - self.tgt.text_start) // 4
                if n >= 2 and np.array_equal(self.ref.norm[a:a + n], self.tgt.norm[b:b + n]):
                    self.func_to[s] = t
                    self.method[s] = "delta-checked"

    def loose_pass(self, wanted):
        """Last chance: same code up to field offsets, one candidate between the neighbours."""
        for s in sorted(wanted):
            if s in self.func_to:
                continue
            below, above = self.anchors(s)
            if below is None or above is None:
                continue
            lo, hi = sorted((s + self.func_to[below] - below, s + self.func_to[above] - above))
            pos = (s - self.ref.text_start) // 4
            full = self.function_length(s)
            for length in (min(full, 16), 8):
                if length < 6 or length > full:
                    continue
                h = hash_of(self.ref.loose, pos, length)
                found = [self.tgt.text_start + 4 * p for p in self.tgt.find(h, length, True)]
                inside = [c for c in found if lo <= c <= hi]
                if len(inside) == 1:
                    self.func_to[s] = inside[0]
                    self.method[s] = "loose"
                    break

    def code_address(self, a):
        """Address in the target of a code address of the reference, with the method used."""
        i = bisect.bisect_right(self.ref.starts, a) - 1
        if i < 0:
            return None, "no function"
        f = self.ref.starts[i]
        if f not in self.func_to:
            return None, "function not found"
        t = self.func_to[f] + (a - f)
        n = min(6, (self.ref.text_end - a) // 4)
        pa, pb = (a - self.ref.text_start) // 4, (t - self.tgt.text_start) // 4
        if n > 0 and pb + n <= len(self.tgt.norm) and not np.array_equal(self.ref.norm[pa:pa + n], self.tgt.norm[pb:pb + n]):
            return None, "code differs at the address"
        return t, self.method[f] + ("" if a == f else "+offset")

    def data_address(self, a):
        """Address of a data item found through the instructions that load it."""
        words = self.ref.words
        pool = np.nonzero(words == a)[0]
        votes = collections.Counter()
        for p in pool:
            pool_addr = self.ref.text_start + 4 * int(p)
            lo = max(0, int(p) - 4096)
            seg = words[lo:int(p)]
            # ldr rX, [pc, #imm] with the up bit: the pool word is at instruction + 8 + imm.
            for k in np.nonzero((seg & 0x0F7F0000) == 0x051F0000)[0]:
                i = lo + int(k)
                if self.ref.text_start + 4 * i + 8 + (int(seg[k]) & 0xFFF) != pool_addr:
                    continue
                if i < 8 or i + 9 > len(self.ref.norm):
                    continue
                h = hash_of(self.ref.norm, i - 8, 17)
                found = self.tgt.find(h, 17)
                if len(found) != 1:
                    continue
                q = found[0] + 8
                w = int(self.tgt.words[q])
                if (w & 0x0F7F0000) != 0x051F0000:
                    continue
                v = self.tgt.word_at(self.tgt.text_start + 4 * q + 8 + (w & 0xFFF))
                if v is not None:
                    votes[v] += 1
        if not votes:
            return None, "no loader found"
        (v, c), = votes.most_common(1)
        if len(votes) > 1:
            return None, "loaders disagree"
        return v, "pool x%d" % c


MODULE_RANGE = (0x6F3000, 0x08000000)


def module_table(folder):
    """Base, memory size and function offsets of every module written by ctrscope."""
    table = {}
    for mp in sorted(os.listdir(folder)):
        if not (mp.startswith("Dll") and mp.endswith(".map")):
            continue
        base, size, funcs = None, 0, set()
        for line in open(os.path.join(folder, mp)):
            r = line.rstrip("\n").split("\t")
            if r[0] == "module":
                base = int(r[2], 16)
            elif r[0] == "seg":
                size = max(size, int(r[3], 16) - base)
            elif r[0] == "func" or (r[0] == "name" and r[3] == "f"):
                funcs.add((int(r[1], 16) & ~1) - base)
        table[mp[:-4]] = (base, size, funcs)
    return table


def find_clusters(table, addrs):
    """The (module, load address) pairs that hold many function starts of the headers."""
    clusters = []
    for name, (_base, size, funcs) in table.items():
        for load in range(MODULE_RANGE[0], 0x7F8000, 0x1000):
            hits = sum(1 for a in addrs if 0 <= a - load < size and (a - load) in funcs)
            if hits >= 20:
                clusters.append((hits, name, load))
    return sorted(clusters, reverse=True)


def module_pass(args, entries):
    table = module_table(args.reference)
    items = {}
    for f, n, x, y, omega, a in entries:
        if a and MODULE_RANGE[0] <= a < MODULE_RANGE[1]:
            items.setdefault(a, (f, n, {"x": x, "y": y, "or": omega}))
    clusters = find_clusters(table, list(items))
    print("module clusters: " + ", ".join("%s at 0x%X (%d function starts)" % (n, b, h) for h, n, b in clusters))
    per_file = collections.defaultdict(collections.Counter)
    for a, (f, _n, _xy) in items.items():
        for h, name, load in clusters:
            _b, size, funcs = table[name]
            if (a - load) in funcs:
                per_file[f][(name, load)] += 1
    refs, tgts, matchers = {}, {}, {}
    rows = []
    implied = collections.defaultdict(collections.Counter)
    for a in sorted(items):
        f, n, known = items[a]
        xy = known[args.game]
        # The header of a domain says which module its addresses belong to; the function
        # starts only decide when the header has no favourite.
        fav = [k for k, _c in per_file[f].most_common() if 0 <= a - k[1] < table[k[0]][1]]
        owner = fav[0] if fav else None
        if owner is None:
            for h, name, load in clusters:
                _b, size, funcs = table[name]
                if 0 <= a - load < size and (a - load) in funcs:
                    owner = (name, load)
                    break
        if owner is None:
            rows.append((a, f, n, "-", None, None, "no module", "unassigned"))
            continue
        name, load = owner
        off = a - load
        ref = refs.get(name) or refs.setdefault(name, Image(args.reference, name))
        if name not in tgts:
            ok = os.path.exists(os.path.join(args.target, name + ".map"))
            tgts[name] = Image(args.target, name) if ok else None
        tgt = tgts[name]
        if tgt is None:
            rows.append((a, f, n, name, off, None, "module absent", "missing"))
            continue
        ctr = ref.base + off
        t, how = None, ""
        for cls, addr in ref.vtables.items():
            if addr == ctr and cls in tgt.vtables:
                t, how = tgt.vtables[cls], "table by class name"
        if t is None and ref.text_start <= ctr < ref.text_end:
            m = matchers.get(name)
            if m is None:
                m = matchers[name] = Matcher(ref, tgt)
                m.pending = m.first_pass()
            i = bisect.bisect_right(ref.starts, ctr) - 1
            if i >= 0 and ref.starts[i] not in m.func_to:
                m.second_pass(m.pending, {ref.starts[i]})
                m.loose_pass({ref.starts[i]})
            t, how = m.code_address(ctr)
        elif t is None:
            t, how = Matcher(ref, tgt).data_address(ctr)
        if t is None:
            rows.append((a, f, n, name, off, None, how, "missing"))
            continue
        toff = t - tgt.base
        rows.append((a, f, n, name, off, toff, how, "found"))
        if xy:
            implied[name][xy - toff] += 1
    stat = collections.Counter(r[7] for r in rows)
    print("module addresses: %d  %s" % (len(rows), dict(stat)))
    for name in sorted(implied):
        c = implied[name]
        top = c.most_common(1)[0]
        print("  %-18s implied load 0x%X x%d, other values %d" % (name, top[0], top[1], sum(c.values()) - top[1]))
    if args.list:
        with open(args.list, "w") as fh:
            for r in rows:
                fh.write("0x%08X\t%s\t+0x%X\t%s\t%s\t%s\t%s:%d\n" % (
                    r[0], r[3], r[4] or 0, ("+0x%X" % r[5]) if r[5] is not None else "-", r[7], r[6], r[1], r[2]))
    return rows


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("reference")
    ap.add_argument("target")
    ap.add_argument("game", choices=("or", "x", "y"))
    ap.add_argument("--list")
    ap.add_argument("--modules", action="store_true", help="map the addresses of the on-demand modules")
    ap.add_argument("--root", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
    args = ap.parse_args()

    entries = read_addresses(args.root)
    if args.modules:
        module_pass(args, entries)
        return 0
    ref, tgt = Image(args.reference), Image(args.target)
    unique = {}
    for f, n, x, y, omega, alpha in entries:
        if alpha:
            unique.setdefault(alpha, (f, n, {"x": x, "y": y, "or": omega}))
    print("reference functions %d, target text %d bytes, %d distinct addresses"
          % (len(ref.starts), 4 * len(tgt.words), len(unique)))

    m = Matcher(ref, tgt)
    pending = m.first_pass()
    print("functions found by their bytes: %d of %d" % (len(m.func_to), len(ref.starts)))
    needed = set()
    for a in unique:
        if TEXT_LO <= a < ref.text_end:
            i = bisect.bisect_right(ref.starts, a) - 1
            if i >= 0:
                needed.add(ref.starts[i])
    m.second_pass(pending, needed)
    m.loose_pass(needed)

    rows = []
    stat = collections.Counter()
    for a in sorted(unique):
        f, n, known = unique[a]
        xy = known[args.game]
        if TEXT_LO <= a < ref.text_end:
            t, how = m.code_address(a)
            kind = "code"
        elif a < 0x6F3000 or 0x08000000 <= a < 0x0A000000:
            t, how = m.data_address(a)
            kind = "data"
        else:
            t, how, kind = None, "module address", "module"
        expected = xy or None
        if t is None:
            status = "missing"
        elif expected is None:
            status = "new"
        else:
            weak = how.startswith(("between", "delta+", "delta ", "loose")) or how in ("delta", "between")
            status = "ok" if t == expected else ("unsure" if weak else "WRONG")
        stat[(kind, status)] += 1
        rows.append((a, kind, t, expected, status, how, f, n))
    for k in sorted(stat):
        print("%-7s %-8s %d" % (k[0], k[1], stat[k]))
    wrong = [r for r in rows if r[4] == "WRONG"]
    for r in wrong[:30]:
        print("WRONG 0x%08X found 0x%08X expected 0x%08X (%s) %s:%d" % (r[0], r[2], r[3], r[5], r[6], r[7]))
    if args.list:
        with open(args.list, "w") as fh:
            for r in rows:
                fh.write("0x%08X\t%s\t%s\t%s\t%s\t%s\t%s:%d\n" % (
                    r[0], r[1], "0x%08X" % r[2] if r[2] is not None else "-",
                    "0x%08X" % r[3] if r[3] is not None else "-", r[4], r[5], r[6], r[7]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
