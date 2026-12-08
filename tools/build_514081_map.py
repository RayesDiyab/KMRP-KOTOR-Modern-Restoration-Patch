#!/usr/bin/env python3
"""Make and prove src/engine/514081-map.json: where each address KMRP uses in build 514077 is
in build 514081 (tools/kmrp_514081.py says what the build makes from it).

Needs both executables, which are never in the repository: build 514077 (CD 1.03, the
Editable file, build-inputs/swkotornopatch.exe by default) and one 514081 file (the European
F96AC62B... or Allard's 7B961A14..., which differ only in 16 bytes of `.rdata`; the other is
checked too when given with --also).

How the two builds are matched:

  1. Both `.text` sections are disassembled, restarting at every call target. Each
     instruction is reduced to its bytes with its address operands zeroed (rel32 branch
     targets; immediates and displacements inside the image).
  2. Functions start at call targets. A function whose reduced body is unique in both builds
     and the same is an anchor (6186 of 7190 on 2026-12-08).
  3. The address operands of anchored code are paired, operand by operand: callees, jump
     targets, data. A callee paired that way whose body changed is aligned instruction by
     instruction, and its equal stretches add pairs too, until nothing new is found.

How an address is resolved, the evidence recorded with it:

  function / instruction   the instruction starting there is paired
  inside                   inside a paired instruction of the same length, same offset
  signature                in changed code: the bytes round it, address operands masked, are
                           found once near where the paired code round it says
  import                   an import address table slot, by DLL and function name
  section                  a section's start or end
  operand N                N operands of paired code held it, and hold the new address
  shift                    data between operands that moved by the same amount

Data is checked against the file: the same bytes, except pointers into the code, which must
resolve to the new pointer (or to the same small function, of which the linker kept another
copy). Every hook site and engine run is proved instruction by instruction: the same
instructions in both builds, every address operand resolving to its counterpart.

Usage:
    python tools/build_514081_map.py --exe 514081.exe [--also other-514081.exe] [--check]

--check compares the map that would be written with the committed one and fails if they
differ (testing/regression/Test-Build514081.py runs it when the executables are present).
"""
from __future__ import annotations

import argparse
import bisect
import collections
import difflib
import hashlib
import json
import pickle
import re
import struct
import sys
import tomllib
from pathlib import Path

import capstone
import pefile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import kmrp_514081 as k  # noqa: E402

BASE = 0x400000
TEXT = (0x401000, 0x73D000)
TEXT_END, DATA_RAW_END, IMAGE_END = 0x73D000, 0x7A4000, 0x86D000
DEFAULT_OLD = ROOT / 'build-inputs' / 'swkotornopatch.exe'
CACHE = ROOT / 'build' / '514081-map'
REFERENCE_SHA = '761F9466F456A83909036BAEBB5C43167D722387BE66E54617BA20A8C49E9886'
# The 514081 files KMRP installs on, with the 4 GB flag set and without (InstallCore.cs).
TARGETS = {
    'F96AC62BEE256DAC66B3F7DA3ED62DA4005B4710868E33FD0DB51164015D8137': 'European build 514081 (the Polish translation, KGMP 1.1)',
    'BEAB02769EBD83FAAE4BC8105D545FE736163808D937FAB7B45774080CF11ED3': 'European build 514081, 4 GB flag set',
    '7B961A140667336D22B06686CBDCBE2DDDF8A0EA13C20A27B63BDC57A75D7628': "Allard's Russian translation 1.72 (514081, 16 bytes changed)",
    'ECF6FA433068E361674A26091C7AE1CD686AC6FEB15BCE2892C20E015AD13E76': "Allard's Russian translation 1.72, 4 GB flag set",
}
# Literals in the image range that are not addresses, so never translated.
NOT_ADDRESSES = {
    0x0046D000: "SizeOfImage of 514077's executable (K1KpmApplier.cpp; 514081's is the map's size_of_image)",
    0x0046CBD8: "SizeOfImage of 514081's executable (K1KpmApplier.cpp, KMRP_BUILD_514081)",
    0x004C3000: "SizeOfImage of Steam's executable (K1KpmApplier.cpp)",
}
# Raised whenever match() changes, so that a cached match is not reused.
MATCHER_VERSION = '1'


# ------------------------------------------------------------------ matching

def _disassemble_range(md, data, lo, hi):
    code = data[lo - BASE:hi - BASE]
    out = []
    for address, size, mnemonic, _ in md.disasm_lite(code, lo):
        raw = code[address - lo:address - lo + size]
        token = bytearray(raw)
        refs = []
        rel_at = 1 if raw[0] in (0xE8, 0xE9) and size == 5 else (
            2 if raw[0] == 0x0F and size == 6 and 0x80 <= raw[1] <= 0x8F else None)
        if rel_at is not None:
            target = (address + size + struct.unpack_from('<i', raw, rel_at)[0]) & 0xFFFFFFFF
            refs.append((rel_at, 'rel', target))
            token[rel_at:rel_at + 4] = b'\0\0\0\0'
        else:
            i = 1
            while i + 4 <= size:
                v = struct.unpack_from('<I', raw, i)[0]
                if BASE <= v < 0x880000:
                    refs.append((i, 'abs', v))
                    token[i:i + 4] = b'\0\0\0\0'
                    i += 4
                else:
                    i += 1
        out.append((address, size, bytes(token) + (b'?' if mnemonic == '.byte' else b''), refs))
    return out


def _disassemble(data, entry):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.skipdata = True
    first = _disassemble_range(md, data, TEXT[0], TEXT[1])
    starts = {entry}
    for va, size, token, refs in first:
        if token[0] == 0xE8:
            starts.update(v for _, kind, v in refs if kind == 'rel' and TEXT[0] <= v < TEXT[1])
    bounds = sorted({TEXT[0], TEXT[1]} | {s for s in starts if TEXT[0] < s < TEXT[1]})
    out = []
    for a, b in zip(bounds, bounds[1:]):
        out += _disassemble_range(md, data, a, b)
    return out, starts


def _bodies(instructions, starts):
    index = {va: i for i, (va, *_rest) in enumerate(instructions)}
    starts = sorted(s for s in starts if s in index)
    bodies = {}
    for n, s in enumerate(starts):
        a = index[s]
        b = index[starts[n + 1]] if n + 1 < len(starts) else len(instructions)
        while b > a + 1 and instructions[b - 1][2] in (b'\xcc', b'\x90'):
            b -= 1
        bodies[s] = (a, b)
    return starts, bodies


def _hash(instructions, span):
    h = hashlib.sha1()
    for _, _, token, _ in instructions[span[0]:span[1]]:
        h.update(bytes([len(token)]) + token)
    return h.digest()


def match(old_data, new_data):
    old_entry = BASE + pefile.PE(data=old_data, fast_load=True).OPTIONAL_HEADER.AddressOfEntryPoint
    new_entry = BASE + pefile.PE(data=new_data, fast_load=True).OPTIONAL_HEADER.AddressOfEntryPoint
    old_ins, old_starts = _disassemble(old_data, old_entry)
    new_ins, new_starts = _disassemble(new_data, new_entry)
    old_starts, old_bodies = _bodies(old_ins, old_starts)
    new_starts, new_bodies = _bodies(new_ins, new_starts)
    old_hash = {s: _hash(old_ins, old_bodies[s]) for s in old_starts}
    new_hash = {s: _hash(new_ins, new_bodies[s]) for s in new_starts}
    old_by, new_by = collections.defaultdict(list), collections.defaultdict(list)
    for s, h in old_hash.items():
        old_by[h].append(s)
    for s, h in new_hash.items():
        new_by[h].append(s)
    fpairs = {}
    for h, olds in old_by.items():
        news = new_by.get(h)
        if len(olds) == 1 and news and len(news) == 1:
            fpairs[olds[0]] = (news[0], 'same body')
    anchors = len(fpairs)
    ipairs = {}
    votes = collections.defaultdict(collections.Counter)

    def pair_span(oa, ob, na):
        for kk in range(ob - oa):
            o, n = old_ins[oa + kk], new_ins[na + kk]
            ipairs[o[0]] = n[0]
            for (oi, ok, ov), (ni, nk, nv) in zip(o[3], n[3]):
                if oi == ni and ok == nk:
                    votes[ov][nv] += 1

    done = set()
    queue = list(fpairs)
    while queue:
        fresh = []
        for of in queue:
            if of in done:
                continue
            done.add(of)
            nf, how = fpairs[of]
            oa, ob = old_bodies[of]
            na, nb = new_bodies[nf]
            if how == 'same body':
                pair_span(oa, ob, na)
            else:
                sm = difflib.SequenceMatcher(None, [x[2] for x in old_ins[oa:ob]], [x[2] for x in new_ins[na:nb]],
                                             autojunk=False)
                for tag, i1, i2, j1, _ in sm.get_opcodes():
                    if tag == 'equal':
                        pair_span(oa + i1, oa + i2, na + j1)
        for ov, counter in list(votes.items()):
            if ov in old_bodies and ov not in fpairs and len(counter) == 1:
                nv = next(iter(counter))
                if nv in new_bodies:
                    fpairs[ov] = (nv, 'callee')
                    fresh.append(ov)
        queue = fresh
    return {'fpairs': fpairs, 'ipairs': ipairs, 'votes': dict(votes), 'anchors': anchors,
            'functions': (len(old_starts), len(new_starts)),
            'old_ins': [(a, s) for a, s, _t, _r in old_ins], 'new_ins': [(a, s) for a, s, _t, _r in new_ins]}


def cached_match(old_data, new_data):
    key = hashlib.sha256(old_data + new_data + MATCHER_VERSION.encode()).hexdigest()[:16]
    path = CACHE / f'match-{key}.pickle'
    if path.is_file():
        return pickle.loads(path.read_bytes())
    result = match(old_data, new_data)
    CACHE.mkdir(parents=True, exist_ok=True)
    path.write_bytes(pickle.dumps(result))
    return result


# ------------------------------------------------------------------ resolving

def _masked(chunk):
    """A regex for chunk with likely address operands as wildcards: a search heuristic only,
    whose hits are then proved instruction by instruction."""
    keep = [True] * len(chunk)
    i = 0
    while i < len(chunk):
        b = chunk[i]
        if b in (0xE8, 0xE9) and i + 5 <= len(chunk):
            keep[i + 1:i + 5] = [False] * 4
            i += 5
            continue
        if b == 0x0F and i + 6 <= len(chunk) and 0x80 <= chunk[i + 1] <= 0x8F:
            keep[i + 2:i + 6] = [False] * 4
            i += 6
            continue
        i += 1
    for i in range(len(chunk) - 3):
        if BASE <= struct.unpack_from('<I', chunk, i)[0] < 0x880000:
            keep[i:i + 4] = [False] * 4
    return b''.join(re.escape(bytes([c])) if kk else b'.' for c, kk in zip(chunk, keep))


def _imports(data):
    pe = pefile.PE(data=data)
    slots = {}
    for entry in pe.DIRECTORY_ENTRY_IMPORT:
        for imp in entry.imports:
            slots[imp.address] = (entry.dll.decode().lower(), imp.name.decode() if imp.name else f'#{imp.ordinal}')
    sections = {s.Name.rstrip(b'\0').decode(): (BASE + s.VirtualAddress, BASE + s.VirtualAddress + s.Misc_VirtualSize)
                for s in pe.sections}
    return slots, sections, pe.OPTIONAL_HEADER.SizeOfImage


class Resolver:
    def __init__(self, m, old: bytes, new: bytes):
        self.ipairs, self.votes, self.fpairs = m['ipairs'], m['votes'], m['fpairs']
        self.old_ins = m['old_ins']
        self.old_size = dict(m['old_ins'])
        self.new_size = dict(m['new_ins'])
        self.old_starts = [a for a, _ in self.old_ins]
        self.new_starts = [a for a, _ in m['new_ins']]
        self.paired_keys = sorted(self.ipairs)
        self.old, self.new = old, new
        old_slots, self.old_sections, _ = _imports(old)
        new_slots, self.new_sections, self.size_of_image = _imports(new)
        by_name = {v: kk for kk, v in new_slots.items()}
        self.iat = {kk: (by_name.get(v), v) for kk, v in old_slots.items()}
        good = []
        for o, c in self.votes.items():
            if TEXT_END <= o < IMAGE_END:
                n, kk = c.most_common(1)[0]
                total = sum(c.values())
                if kk == total or (kk >= 3 and kk * 10 >= total * 9):
                    good.append((o, n - o))
        good.sort()
        self.data_votes = good
        self.data_keys = [o for o, _ in good]
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.memo = {}

    # code
    def _signature(self, old):
        i = bisect.bisect_left(self.paired_keys, old)
        shifts = [self.ipairs[self.paired_keys[j]] - self.paired_keys[j]
                  for j in (i - 1, i) if 0 <= j < len(self.paired_keys)]
        hits = []
        for before, after in ((8, 24), (16, 32), (16, 48), (32, 64), (48, 96)):
            a = old - BASE - before
            pattern = _masked(self.old[a:a + before + after])
            lo = max(0x1000, old - BASE + min(shifts, default=0) - 0x4000 - before)
            hi = min(TEXT_END - BASE, old - BASE + max(shifts, default=0) + 0x4000 + after)
            hits = [lo + mm.start() + before for mm in re.finditer(pattern, self.new[lo:hi], re.S)]
            if len(hits) == 1:
                new = BASE + hits[0]
                if self.equivalent_code(old, new, 1)[0]:
                    return new, f'signature, shift {new - old:+#x}'
                return None, 'signature found once but the instructions differ'
            if not hits:
                break
        return None, 'not found once' + (f' ({len(hits)} matches)' if hits else '')

    def code(self, old):
        if old in self.ipairs:
            return self.ipairs[old], 'function' if old in self.fpairs else 'instruction'
        i = bisect.bisect_right(self.old_starts, old) - 1
        start = self.old_starts[i]
        size = self.old_size[start]
        if start < old < start + size and start in self.ipairs and self.new_size.get(self.ipairs[start]) == size:
            return self.ipairs[start] + (old - start), f'inside {start:08X}+{old - start}'
        return self._signature(old)

    def same_function(self, old, new, limit=64):
        a, b = self.old[old - BASE:old - BASE + limit], self.new[new - BASE:new - BASE + limit]
        end = None
        for address, size, mnemonic, _ in self.md.disasm_lite(a, old):
            if mnemonic in ('ret', 'jmp'):
                end = address - old + size
                break
        return end is not None and re.fullmatch(_masked(a[:end]), b[:end], re.S) is not None

    # data
    def _check(self, old, new, n):
        if old + n > DATA_RAW_END or new + n > DATA_RAW_END:
            return None
        a, b = self.old[old - BASE:old - BASE + n], self.new[new - BASE:new - BASE + n]
        i = 0
        while i < n:
            if i + 4 <= n:
                va, vb = struct.unpack_from('<I', a, i)[0], struct.unpack_from('<I', b, i)[0]
                if TEXT[0] <= va < TEXT_END:
                    if self.code(va)[0] != vb and not self.same_function(va, vb):
                        return False
                    i += 4
                    continue
                if TEXT_END <= va < IMAGE_END and va != vb:
                    if self.data(va, False)[0] != vb:
                        return False
                    i += 4
                    continue
            if a[i] != b[i]:
                return False
            i += 1
        return True

    def _pointer_run(self, old):
        if old + 4 > DATA_RAW_END:
            return 4
        n = 4
        first = struct.unpack_from('<I', self.old, old - BASE)[0]
        if not TEXT[0] <= first < TEXT_END:
            return 4
        while n < 64 and old + n + 4 <= DATA_RAW_END and TEXT[0] <= struct.unpack_from('<I', self.old, old - BASE + n)[0] < TEXT_END:
            n += 4
        return n

    def data(self, old, check=True):
        for name, (lo, hi) in self.old_sections.items():
            if old in (lo, hi) and name in self.new_sections:
                nlo, nhi = self.new_sections[name]
                return (nlo if old == lo else nhi), f"section {name} {'start' if old == lo else 'end'}"
        if old in self.iat:
            new, name = self.iat[old]
            return (new, 'import ' + '!'.join(name)) if new else (None, 'import missing in 514081')
        result = None
        c = self.votes.get(old)
        if c:
            n, kk = c.most_common(1)[0]
            total = sum(c.values())
            if kk == total or (kk >= 3 and kk * 10 >= total * 9):
                result = (n, f'operand {kk}' + ('' if kk == total else f' of {total}'))
        if result is None:
            i = bisect.bisect_right(self.data_keys, old)
            lo = self.data_votes[i - 1] if i > 0 else None
            hi = self.data_votes[i] if i < len(self.data_votes) else None
            if not (lo and hi and lo[1] == hi[1]):
                return None, 'no operand holds it, and the operands round it moved differently'
            result = (old + lo[1], f'shift {lo[1]:+#x}')
        if check:
            ok = self._check(old, result[0], self._pointer_run(old))
            if ok is False:
                return None, f'{result[1]} gives {result[0]:08X}, but the contents differ'
            result = (result[0], result[1] + (', contents agree' if ok else ', uninitialised'))
        return result

    def resolve(self, old):
        if old not in self.memo:
            if TEXT[0] <= old < TEXT_END:
                self.memo[old] = self.code(old)
            elif TEXT_END <= old < IMAGE_END:
                self.memo[old] = self.data(old)
            else:
                self.memo[old] = (None, 'outside the image')
        return self.memo[old]

    # proofs
    def _start_of(self, starts, va):
        i = bisect.bisect_right(starts, va) - 1
        return starts[i] if i >= 0 else va

    def equivalent_code(self, old, new, length, before=0, after=0):
        """Whether the instructions covering [old - before, old + length + after) are, in
        514081 at new, the same instructions with every address operand resolving to its
        counterpart. (ok, why)."""
        o0 = self._start_of(self.old_starts, old - before)
        n0 = new - (old - o0)
        end = old + length + after
        a = self.old[o0 - BASE:end - BASE + 16]
        b = self.new[n0 - BASE:n0 - BASE + len(a)]
        ia = list(self.md.disasm_lite(a, o0))
        ib = list(self.md.disasm_lite(b, n0))
        for x, y in zip(ia, ib):
            if x[0] >= end:
                return True, 'same'
            if x[1] != y[1] or x[2] != y[2]:
                return False, f'{x[2]} {x[3]} at {x[0]:08X} is {y[2]} {y[3]} in 514081'
            ra = bytearray(self.old[x[0] - BASE:x[0] - BASE + x[1]])
            rb = bytearray(self.new[y[0] - BASE:y[0] - BASE + y[1]])
            try:
                ops = list(k.code_operands(bytes(ra), x[0]))
            except k.MapError:
                return False, f'undecodable at {x[0]:08X}'
            for off, kind, value in ops:
                nv = struct.unpack_from('<I', rb, off)[0]
                if kind == 'rel':
                    nv = (y[0] + off + 4 + struct.unpack_from('<i', rb, off)[0]) & 0xFFFFFFFF
                mapped = value if k.BLOCK[0] <= value < k.BLOCK[1] else self.resolve(value)[0]
                if mapped != nv and not (TEXT[0] <= value < TEXT_END and self.same_function(value, nv)):
                    return False, f'operand {value:08X} at {x[0]:08X} is {nv:08X} in 514081, not {mapped and hex(mapped)}'
                ra[off:off + 4] = b'\0\0\0\0'
                rb[off:off + 4] = b'\0\0\0\0'
            # short branches: relative, so the same bytes reach the same place only if
            # their targets are counterparts
            if x[2].startswith('j') or x[2] in ('loop', 'jecxz'):
                if x[1] == 2:
                    ta = (x[0] + 2 + struct.unpack_from('<b', ra, 1)[0]) & 0xFFFFFFFF
                    tb = (y[0] + 2 + struct.unpack_from('<b', rb, 1)[0]) & 0xFFFFFFFF
                    if self.resolve(ta)[0] != tb:
                        return False, f'short branch at {x[0]:08X} reaches {tb:08X}, not the counterpart of {ta:08X}'
                    ra[1] = rb[1] = 0
            if ra != rb:
                return False, f'{x[2]} {x[3]} at {x[0]:08X} differs in 514081'
        return False, 'ran out of instructions'


# ------------------------------------------------------------------ what KMRP uses

def native_hooks():
    import build_native_kpatch as native
    return [h for h, _ in native.option_hooks()], [h for h, when in native.option_hooks()
                                                  if when == k.OPTION_NATIVE_TO_514081]


def controller_hooks():
    import build_controller_kpatch as controller
    return controller.hooks()


def engine_parts():
    import build_native_engine as engine
    return engine.parts()


def collect():
    """Every address and guarded span KMRP needs on 514081: {va: [why]}, {va: (length, why)}."""
    addresses = collections.defaultdict(list)
    guards = {}

    def guard(va, length, why):
        old_len = guards.get(va, (0, None))[0]
        guards[va] = (max(length, old_len), why if length >= old_len else guards[va][1])

    for value, where in k.source_addresses().items():
        if value not in NOT_ADDRESSES and not (k.BLOCK[0] <= value < k.BLOCK[1]):
            addresses[value] += where
    hooks, talk = native_hooks()
    talk_sites = {h['address'] for h in talk}
    for h in hooks + controller_hooks():
        if h['address'] in talk_sites:
            continue
        name = h.get('function', h.get('type'))
        guard(h['address'], len(h['original_bytes']), f'hook {name}')
        addresses[h['address']].append(f'hook {name}')
        if 'consumed_exit_address' in h:
            addresses[h['consumed_exit_address']].append(f'exit of {name}')
        if h.get('type') == 'replace':
            for _, _, value in k.code_operands(bytes(h['replacement_bytes']), h['address']):
                addresses[value].append(f'replace code of hook at {h["address"]:08X}')
        elif 'replacement_bytes' in h:
            for _, _, value in k.simple_hook_branches(h):
                addresses[value].append(f'branch of simple hook at {h["address"]:08X}')
    parts = engine_parts()
    for feature, va, old, new in parts['runs']:
        guard(va, len(old), 'engine run')
        if va < TEXT_END:
            addresses[va].append('engine run')
    for value, why in parts['block_references']:
        addresses[value].append(why)
    for va, _size, _kind, _base in parts['fields']:
        if va < k.BLOCK[0]:
            addresses[va].append('resolution field')
    return addresses, guards, talk


def prove_guard(r, va, length, why, new_va):
    """Proof that the span is the same code (or data) in 514081 at new_va."""
    if va < TEXT_END:
        if why.startswith('hook'):
            for before, after in ((16, 24), (8, 16), (0, 8)):
                ok, reason = r.equivalent_code(va, new_va, length, before, after)
                if ok:
                    return f'-{before}/+{after} the same'
            ok, reason = r.equivalent_code(va, new_va, length)
            if not ok:
                raise k.MapError(f'{why} at {va:08X}: {reason}')
            return 'the hooked bytes the same'
        ok, reason = r.equivalent_code(va, new_va, length)
        if not ok:
            raise k.MapError(f'{why} at {va:08X}: {reason}')
        return 'the same'
    if r._check(va, new_va, length) is False:
        raise k.MapError(f'{why} at {va:08X}: contents differ')
    return 'contents agree'


def make_map(old: bytes, new: bytes, log=print):
    m = cached_match(old, new)
    log(f"{m['functions'][0]} / {m['functions'][1]} functions; {m['anchors']} the same; "
        f"{len(m['fpairs'])} paired; {len(m['ipairs'])} instructions paired")
    r = Resolver(m, old, new)
    addresses, guards, talk = collect()
    out_addresses, problems = {}, []
    for va in sorted(addresses):
        new_va, how = r.resolve(va)
        if new_va is None:
            problems.append(f'{va:08X} ({", ".join(sorted(set(addresses[va]))[:3])}): {how}')
            continue
        out_addresses[va] = (new_va, how)
    # What an engine run that starts on an instruction writes itself (k.run_operands): the
    # branch targets of its new code, known only once the run's own start is resolved.
    parts = engine_parts()
    relocations = {va: kind for kind, va in parts['relocations']}
    for feature, va, old_bytes, new_bytes in parts['runs']:
        code = va in out_addresses and k.starts_instruction(out_addresses[va][1])
        for _, _, value in k.run_operands(va, old_bytes, new_bytes, relocations, code):
            if value in out_addresses:
                continue
            new_va, how = r.resolve(value)
            if new_va is None:
                problems.append(f'{value:08X} (engine run at {va:08X}): {how}')
                continue
            out_addresses[value] = (new_va, how)
    out_addresses = dict(sorted(out_addresses.items()))
    out_guards = {}
    for va in sorted(guards):
        length, why = guards[va]
        new_va = out_addresses.get(va, (None,))[0]
        if new_va is None:
            new_va, how = r.resolve(va)
            if new_va is None:
                problems.append(f'{why} {va:08X}: {how}')
                continue
        try:
            proof = prove_guard(r, va, length, why, new_va)
        except k.MapError as error:
            problems.append(str(error))
            continue
        out_guards[va] = (new_va, old[va - BASE:va - BASE + length], new[new_va - BASE:new_va - BASE + length],
                          f'{why}; {proof}')
    if problems:
        raise k.MapError('unproven:\n  ' + '\n  '.join(problems))
    data = {
        'format': 1,
        'about': ('Where each address KMRP uses in build 514077 is in build 514081. Made by '
                  'tools/build_514081_map.py from both executables; read by tools/kmrp_514081.py. '
                  'Do not edit by hand.'),
        'reference': {'build': '514077', 'sha256': REFERENCE_SHA},
        'target': {'build': '514081', 'size_of_image': f'{r.size_of_image:#010x}',
                   'executables': dict(sorted(TARGETS.items()))},
        'omitted_hooks': {f'{h["address"]:#010x}': f'{h.get("function", h["type"])}: the female talk table, which 514081 keeps itself'
                          for h in talk},
        'not_addresses': {f'{va:#010x}': why for va, why in sorted(NOT_ADDRESSES.items())},
        'addresses': {f'{va:#010x}': {'to': f'{nv:#010x}', 'by': how} for va, (nv, how) in out_addresses.items()},
        'guards': {f'{va:#010x}': {'to': f'{nv:#010x}', 'from': a.hex(), 'bytes': b.hex(), 'by': why}
                   for va, (nv, a, b, why) in out_guards.items()},
    }
    return data


PROOF_ORDER = ('-16/+24 the same', '-8/+16 the same', '-0/+8 the same', 'the hooked bytes the same')


def merge_proofs(data, made):
    """The map one more executable gives, folded into data: the same addresses and bytes, and
    for each guard the narrowest proof window that held in every executable. Allard's 16
    changed bytes are a translated label that a wide window around its hook reads, so there
    the -8/+16 window is what both builds prove. None when anything else differs."""
    if {key: value for key, value in made.items() if key != 'guards'} != \
            {key: value for key, value in data.items() if key != 'guards'}:
        return None
    if set(made['guards']) != set(data['guards']):
        return None
    merged = dict(data, guards={})
    for va, mine in data['guards'].items():
        theirs = made['guards'][va]
        if {x: y for x, y in mine.items() if x != 'by'} != {x: y for x, y in theirs.items() if x != 'by'}:
            return None
        if mine['by'] != theirs['by']:
            why, _, a = mine['by'].rpartition('; ')
            other, _, b = theirs['by'].rpartition('; ')
            if why != other or a not in PROOF_ORDER or b not in PROOF_ORDER:
                return None
            mine = dict(mine, by=f'{why}; {max(a, b, key=PROOF_ORDER.index)}')
        merged['guards'][va] = mine
    return merged


def render(data) -> str:
    return json.dumps(data, indent=1, ensure_ascii=True) + '\n'


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--old', type=Path, default=DEFAULT_OLD, help='build 514077 (CD 1.03)')
    parser.add_argument('--exe', type=Path, required=True, help='a 514081 executable')
    parser.add_argument('--also', type=Path, action='append', default=[], help='another 514081 executable to check')
    parser.add_argument('--check', action='store_true', help='fail if the committed map differs')
    args = parser.parse_args()
    old = args.old.read_bytes()
    if hashlib.sha256(old).hexdigest().upper() != REFERENCE_SHA:
        raise SystemExit(f'{args.old} is not build 514077 (CD 1.03, {REFERENCE_SHA[:8]}...)')
    data = None
    for path in [args.exe] + args.also:
        new = bytearray(path.read_bytes())
        sha = hashlib.sha256(new).hexdigest().upper()
        if sha not in TARGETS:
            raise SystemExit(f'{path} is not a 514081 executable KMRP knows ({sha[:8]}...)')
        # the 4 GB flag is one bit of the header; the map is made from the file without it
        offset = struct.unpack_from('<I', new, 0x3C)[0] + 4 + 18
        characteristics = struct.unpack_from('<H', new, offset)[0]
        struct.pack_into('<H', new, offset, characteristics & ~0x20)
        print(f'{path.name}: {TARGETS[sha]}')
        made = make_map(old, bytes(new))
        if data is None:
            data = made
        else:
            merged = merge_proofs(data, made)
            if merged is None:
                raise SystemExit(f'{path} gives another map than {args.exe}')
            data = merged
    text = render(data)
    if args.check:
        current = k.MAP_PATH.read_text(encoding='utf-8') if k.MAP_PATH.is_file() else ''
        if current != text:
            raise SystemExit(f'{k.MAP_PATH.relative_to(ROOT)} is not up to date: run this tool without --check')
        print(f'{k.MAP_PATH.relative_to(ROOT)} is up to date')
        return
    k.MAP_PATH.write_text(text, encoding='utf-8', newline='\n')
    print(f"{k.MAP_PATH.relative_to(ROOT)}: {len(data['addresses'])} addresses, {len(data['guards'])} guarded spans, "
          f"{len(data['omitted_hooks'])} hooks left out")


if __name__ == '__main__':
    main()
