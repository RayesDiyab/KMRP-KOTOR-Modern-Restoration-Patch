#!/usr/bin/env python3
"""KMRP on build 514081: the address map and what the build makes from it, without a game file.

The European build 514081 is the swkotor.exe the Polish translation and the KotOR Global Mod
Pack (KGMP 1.1) install, and, with 16 bytes changed, Allard's Russian translation 1.72. It is
another compile of the same program as build 514077 (CD 1.03, GOG, Steam): most functions are
the same instructions at other addresses, `.data` keeps every address, `.rdata` moves by up to
0x20 bytes, and the code moves by different amounts from one function to the next.

KMRP has one implementation. Everything it knows about the game is written for 514077, and
for 514081 the build translates it through `src/engine/514081-map.json`:

  module sources   every image address written in KMRP's C++ (a literal from 0x00401000 to
                   the engine block's end) is replaced in a copy under build/, which is
                   compiled again with KMRP_BUILD_514081 defined (translate_sources);
  hooks            each hook's address, consumed exit and original bytes, and the absolute
                   operands of a replace hook's code (translate_hooks); the eight hooks of the
                   `female-talk-table` option are left out, as 514081 keeps the talk table's
                   gender at the player's sex itself (docs/translated-executables.md);
  engine recipe    tools/build_native_engine.py, build(target='514081'), with the helpers here.

The map is made and proved by tools/build_514081_map.py, which needs both executables; this
file only reads it, and fails on any address the map lacks, so a new address in the sources
cannot reach a 514081 build untranslated.
"""
from __future__ import annotations

import json
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MAP_PATH = ROOT / 'src' / 'engine' / '514081-map.json'
SOURCE_DIR = ROOT / 'src' / 'controller-native'
SOURCE_SUFFIXES = ('.cpp', '.h', '.inc', '.c')
# The image KMRP's addresses lie in: .text, .rdata, .data and .rsrc of either build, and the
# engine block that follows them (BLOCK_VA in tools/build_windows_engine.py).
IMAGE = (0x00401000, 0x00878000)
BLOCK = (0x0086D000, 0x00878000)
TEXT_END = 0x0073D000
OPTION_NATIVE_TO_514081 = 'female-talk-table'
RERUN = 'run tools/build_514081_map.py with both executables to bring src/engine/514081-map.json up to date'


class MapError(ValueError):
    pass


# How the map says an address was found (tools/build_514081_map.py, Resolver.resolve) when
# an instruction starts there in both builds.
STARTS = ('function', 'instruction', 'signature')


def starts_instruction(by: str) -> bool:
    return by.replace(',', ' ').split(' ')[0] in STARTS


# ------------------------------------------------------------------ the map

class AddressMap:
    """src/engine/514081-map.json: 514077 address -> 514081 address, with the evidence."""

    def __init__(self, data: dict):
        if data.get('format') != 1:
            raise MapError('unsupported 514081 map format')
        self.data = data
        self.addresses = {int(k, 16): int(v['to'], 16) for k, v in data['addresses'].items()}
        self.by = {int(k, 16): v['by'] for k, v in data['addresses'].items()}
        self.not_addresses = {int(k, 16) for k in data['not_addresses']}
        self.guards = {int(k, 16): (int(v['to'], 16), bytes.fromhex(v['from']), bytes.fromhex(v['bytes']))
                       for k, v in data['guards'].items()}
        self.size_of_image = int(data['target']['size_of_image'], 16)

    @classmethod
    def load(cls, path: Path = MAP_PATH) -> 'AddressMap':
        if not path.is_file():
            raise MapError(f'{path.relative_to(ROOT)} is missing: {RERUN}')
        return cls(json.loads(path.read_text(encoding='utf-8')))

    def address(self, old: int, what: str = '') -> int:
        if BLOCK[0] <= old < BLOCK[1]:
            return old
        try:
            return self.addresses[old]
        except KeyError:
            raise MapError(f'{old:#010x}{" (" + what + ")" if what else ""} is not in the 514081 map: {RERUN}') from None

    def starts_instruction(self, old: int) -> bool:
        """Whether the map found an instruction (or a function) starting at old, rather than
        a place inside one, such as an immediate an engine run rewrites."""
        return starts_instruction(self.by.get(old, ''))

    def guard(self, old: int, original: bytes, what: str = '') -> tuple[int, bytes]:
        """514081's address and bytes for the `original` 514077 bytes at `old`."""
        try:
            new, recorded, current = self.guards[old]
        except KeyError:
            raise MapError(f'no 514081 guard for {old:#010x}{" (" + what + ")" if what else ""}: {RERUN}') from None
        if not recorded.startswith(bytes(original)) or len(current) < len(original):
            raise MapError(f'the 514077 bytes at {old:#010x} changed since the map was made: {RERUN}')
        return new, current[:len(original)]


# ------------------------------------------------------------------ module sources

def _code_only(text: str) -> str:
    """The text with comments, string and character literals blanked; lengths and line
    breaks kept, so positions in it are positions in the text."""
    out = []
    i, n = 0, len(text)
    while i < n:
        if text.startswith('//', i):
            j = text.find('\n', i)
            j = n if j < 0 else j
            out.append(' ' * (j - i))
            i = j
        elif text.startswith('/*', i):
            j = text.find('*/', i + 2)
            j = n if j < 0 else j + 2
            out.append(''.join(c if c == '\n' else ' ' for c in text[i:j]))
            i = j
        elif re.match(r'(?:u8|[LuU])?R"', text[i:i + 4]) and (i == 0 or not (text[i - 1].isalnum() or text[i - 1] == '_')):
            m = re.match(r'(?:u8|[LuU])?R"([^()\\ ]{0,16})\(', text[i:])
            if not m:
                out.append(text[i])
                i += 1
                continue
            close = ')' + m.group(1) + '"'
            j = text.find(close, i + m.end())
            j = n if j < 0 else j + len(close)
            out.append(''.join(c if c == '\n' else ' ' for c in text[i:j]))
            i = j
        elif text[i] in '"\'':
            quote = text[i]
            j = i + 1
            while j < n and text[j] != quote and text[j] != '\n':
                j += 2 if text[j] == chr(92) else 1
            j = min(j + 1, n)
            out.append(quote + ' ' * (j - i - 2) + (quote if j - i >= 2 else ''))
            i = j
        else:
            out.append(text[i])
            i += 1
    return ''.join(out)


_HEX = re.compile(r'\b0[xX]([0-9A-Fa-f]+)([uUlL]*)\b')
_DEC = re.compile(r'(?<![\w.])([1-9][0-9]{6})([uUlL]*)\b')


def source_files() -> list[Path]:
    return sorted(p for p in SOURCE_DIR.iterdir() if p.is_file() and p.suffix in SOURCE_SUFFIXES)


def literals(text: str):
    """Every image address written in code: (start, end, value, digits, upper) for each hex
    literal from IMAGE[0] up to IMAGE[1]. A decimal literal in that range raises: write it
    in hex, so that it is found."""
    code = _code_only(text)
    for m in _DEC.finditer(code):
        if IMAGE[0] <= int(m.group(1)) < IMAGE[1]:
            line = text.count('\n', 0, m.start()) + 1
            raise MapError(f'decimal literal {m.group(1)} on line {line} is in the image range; write it in hex')
    for m in _HEX.finditer(code):
        value = int(m.group(1), 16)
        if IMAGE[0] <= value < IMAGE[1]:
            digits = m.group(1)
            yield m.start(), m.start() + 2 + len(digits), value, len(digits), digits.upper() == digits


def source_addresses() -> dict[int, list[str]]:
    """Every image address in the module sources, with where it is written."""
    found: dict[int, list[str]] = {}
    for path in source_files():
        text = path.read_text(encoding='utf-8')
        for start, _, value, _, _ in literals(text):
            found.setdefault(value, []).append(f'{path.name}:{text.count(chr(10), 0, start) + 1}')
    return found


def translate_source(text: str, amap: AddressMap, name: str = '') -> str:
    out = []
    at = 0
    for start, end, value, digits, upper in literals(text):
        out.append(text[at:start])
        if value in amap.not_addresses:
            new = value
        else:
            new = amap.address(value, f'{name}:{text.count(chr(10), 0, start) + 1}')
        hex_digits = f'{new:0{digits}X}' if upper else f'{new:0{digits}x}'
        out.append(text[start:start + 2] + hex_digits)
        at = end
    out.append(text[at:])
    return ''.join(out)


def translate_sources(out_dir: Path, amap: AddressMap | None = None) -> int:
    """Copies of every module source with their addresses translated, in out_dir (created,
    and emptied of sources first). Returns how many literals were translated."""
    amap = amap or AddressMap.load()
    out_dir.mkdir(parents=True, exist_ok=True)
    for old in out_dir.iterdir():
        if old.is_file() and old.suffix in SOURCE_SUFFIXES:
            old.unlink()
    count = 0
    for path in source_files():
        raw = path.read_bytes()
        text = raw.decode('utf-8')
        translated = translate_source(text, amap, path.name)
        count += sum(1 for _ in literals(text))
        (out_dir / path.name).write_bytes(translated.encode('utf-8'))
    return count


# ------------------------------------------------------------------ hooks

def _disassembler():
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    return md


def code_operands(code: bytes, at: int, short: bool = False):
    """The image addresses in x86 code at `at`: (offset of the 4-byte field, kind, value),
    kind 'rel' for a rel32 branch (value its target) or 'abs' for an immediate or a
    displacement in the image; with short, also 'short' for a one-byte branch (the offset of
    its byte). Decoded instruction by instruction; raises if the bytes do not decode to
    their end."""
    from capstone import x86
    md = _disassembler()
    end = 0
    for ins in md.disasm(bytes(code), at):
        end = ins.address - at + ins.size
        enc = ins.bytes
        if (ins.group(x86.X86_GRP_JUMP) or ins.group(x86.X86_GRP_CALL)) and ins.operands and \
                ins.operands[0].type == x86.X86_OP_IMM:
            target = ins.operands[0].imm & 0xFFFFFFFF
            if ins.size >= 5 and (enc[0] in (0xE8, 0xE9) or (enc[0] == 0x0F and 0x80 <= enc[1] <= 0x8F)):
                yield ins.address - at + ins.size - 4, 'rel', target
            elif short and ins.size == 2:
                yield ins.address - at + 1, 'short', target
            continue
        for op in ins.operands:
            if op.type == x86.X86_OP_IMM and IMAGE[0] <= (op.imm & 0xFFFFFFFF) < IMAGE[1] and ins.imm_size == 4:
                yield ins.address - at + ins.imm_offset, 'abs', op.imm & 0xFFFFFFFF
            elif op.type == x86.X86_OP_MEM and IMAGE[0] <= (op.mem.disp & 0xFFFFFFFF) < IMAGE[1] and ins.disp_size == 4:
                yield ins.address - at + ins.disp_offset, 'abs', op.mem.disp & 0xFFFFFFFF
    if end != len(code):
        raise MapError(f'code at {at:#010x} does not decode to its end')


def translate_hook(hook: dict, amap: AddressMap) -> dict:
    h = dict(hook)
    old = hook['address']
    new, current = amap.guard(old, bytes(hook['original_bytes']), hook.get('function', hook.get('type', '')))
    h['address'] = new
    h['original_bytes'] = list(current)
    if 'consumed_exit_address' in hook:
        h['consumed_exit_address'] = amap.address(hook['consumed_exit_address'], f'exit of {old:#010x}')
    if 'replacement_bytes' in hook and hook.get('type') == 'replace':
        code = bytearray(hook['replacement_bytes'])
        for offset, kind, value in code_operands(bytes(code), old, short=True):
            if kind == 'short':
                # KPM runs a replace hook's code elsewhere: a short branch may only stay in it.
                if not old <= value < old + len(code):
                    raise MapError(f'replace hook at {old:#010x} has a short branch out of its code')
                continue
            if kind == 'rel':
                raise MapError(f'replace hook at {old:#010x} has a relative branch, which its trampoline moves')
            struct.pack_into('<I', code, offset, amap.address(value, f'replace hook at {old:#010x}'))
        h['replacement_bytes'] = list(code)
    elif 'replacement_bytes' in hook:
        code = bytearray(hook['replacement_bytes'])
        for offset, kind, value in simple_hook_branches(hook):
            target = amap.address(value, f'simple hook at {old:#010x}')
            if kind == 'rel':
                struct.pack_into('<i', code, offset, target - (new + offset + 4))
                continue
            distance = target - (new + offset + 1)
            if not -128 <= distance < 128:
                raise MapError(f"simple hook at {old:#010x} branches to {value:#010x}, out of a short branch's reach")
            struct.pack_into('<b', code, offset, distance)
        h['replacement_bytes'] = list(code)
    return h


def simple_hook_branches(hook: dict) -> list:
    """The branches a simple hook writes in place to code outside its own bytes, as
    (offset, kind, value): 0x0062785F's `75 3F`, for one, a jne to 0x006278A0 where the
    game's went to 0x006278B8. Their targets are in the map like any other address, so
    the branch is aimed again from the hook's 514081 address. An address operand in a
    simple hook's bytes is refused: none has one."""
    old = hook['address']
    found = []
    for offset, kind, value in code_operands(bytes(hook['replacement_bytes']), old, short=True):
        if kind == 'abs':
            raise MapError(f'simple hook at {old:#010x} writes an address operand')
        if not old <= value < old + len(hook['replacement_bytes']):
            found.append((offset, kind, value))
    return found


def run_operands(va: int, old: bytes, new: bytes, relocations: dict, code: bool) -> list:
    """The game addresses an engine run writes itself: each branch target or address
    operand of its new code whose bytes the run changes, that no relocation covers, as
    (offset, kind, value) with code_operands' kinds. 0x006DE08E's run, for one, puts a
    jmp to 0x006DE0D1 over two instructions. Only for a run that starts on an instruction
    (code, which the map records): most runs rewrite an immediate, and 0x00403D6C's
    `70 0D 00 00` (3440) would read as a jo. Those have none; their bytes are checked in
    translate_engine instead."""
    if not code:
        return []
    try:
        operands = list(code_operands(bytes(new), va, short=True))
    except MapError:
        return []
    found = []
    for offset, kind, value in operands:
        width = 1 if kind == 'short' else 4
        if bytes(new[offset:offset + width]) == bytes(old[offset:offset + width]) or va + offset in relocations:
            continue
        if kind == 'short' and va <= value < va + len(new):
            continue
        if IMAGE[0] <= value < IMAGE[1] and not BLOCK[0] <= value < BLOCK[1]:
            found.append((offset, kind, value))
    return found


def translate_engine(parts: dict, amap: AddressMap | None = None) -> dict:
    """tools/build_native_engine.py's parts() for 514081.

    Each run moves to its 514081 address and guards 514081's bytes there. Of its new bytes,
    those the run leaves as they were take 514081's value (its own address operands), a game
    address the run writes itself is translated (run_operands), the other bytes it changes
    are kept, and new bytes that would leave a 514077 address where 514081's differs are
    refused. A rel32 into the block is aimed again from
    the run's new place; an absolute block address is the same in both. In the block, every
    branch out to the game and every game address among the operands is translated; the
    block itself stays where it is, and moves at run time as before (kpm_relocations.py)."""
    amap = amap or AddressMap.load()
    kinds = {va: kind for kind, va in parts['relocations']}
    runs, moved = [], []
    for feature, va, old, new in parts['runs']:
        new_va, guard = amap.guard(va, old, 'engine run')
        out = bytearray(new)
        fields = sorted((f, kind) for f, kind in kinds.items() if va <= f < va + len(old))
        in_field = set()
        for f, kind in fields:
            if f + 4 > va + len(old) or kind not in ('IN', 'ABS'):
                raise MapError(f'relocation {kind} at {f:#010x} does not fit the engine run at {va:#010x}')
            in_field.update(range(f - va, f - va + 4))
        own = run_operands(va, old, new, kinds, amap.starts_instruction(va))
        for offset, kind, value in own:
            in_field.update(range(offset, offset + (1 if kind == 'short' else 4)))
        for i in range(len(old)):
            if i in in_field:
                continue
            if new[i] == old[i]:
                out[i] = guard[i]
            elif guard[i] != old[i]:
                # A byte of a 514077 address operand that the run rewrites: allowed when the
                # instruction is replaced by one with no address there (0x006944A8's fdivr
                # [0x00747748] becomes fidivr [ebx+0x0C]), refused when the new bytes still
                # hold an address, which would be 514077's.
                for w in range(max(0, i - 3), min(i, len(new) - 4) + 1):
                    if IMAGE[0] <= struct.unpack_from('<I', new, w)[0] < IMAGE[1] and va + w not in kinds \
                            and w not in in_field:
                        raise MapError(f'the engine run at {va:#010x} writes an address at byte {w} over one '
                                       f'that differs in 514081')
        for f, kind in fields:
            i = f - va
            if kind == 'IN':
                target = (f + 4 + struct.unpack_from('<i', new, i)[0]) & 0xFFFFFFFF
                struct.pack_into('<i', out, i, target - (new_va + i + 4))
        for offset, kind, value in own:
            target = amap.address(value, f'engine run at {va:#010x}')
            if kind == 'rel':
                struct.pack_into('<i', out, offset, target - (new_va + offset + 4))
            elif kind == 'abs':
                struct.pack_into('<I', out, offset, target)
            else:
                distance = target - (new_va + offset + 1)
                if not -128 <= distance < 128:
                    raise MapError(f'the engine run at {va:#010x} branches to {value:#010x}, out of a short '
                                   f"branch's reach in 514081")
                struct.pack_into('<b', out, offset, distance)
        runs.append((feature, new_va, bytes(guard), bytes(out)))
        moved.append((va, len(old), new_va))

    def move(va, what):
        for old_va, length, new_va in moved:
            if old_va <= va < old_va + length:
                return new_va + va - old_va
        raise MapError(f'{what} at {va:#010x} is in no engine run')

    relocations = [(kind, va if BLOCK[0] <= va < BLOCK[1] else move(va, f'relocation {kind}'))
                   for kind, va in parts['relocations']]
    block = bytearray(parts['block'])
    for pc in sorted(parts['instructions']):
        ins = parts['instructions'][pc]
        raw = bytes(block[pc - BLOCK[0]:pc - BLOCK[0] + ins.size])
        for offset, kind, value in code_operands(raw, pc):
            if BLOCK[0] <= value < BLOCK[1]:
                continue
            field = pc + offset
            new = amap.address(value, f'engine block at {pc:#010x}')
            if kind == 'rel':
                struct.pack_into('<i', block, field - BLOCK[0], new - (field + 4))
            else:
                struct.pack_into('<I', block, field - BLOCK[0], new)
    fields = []
    for va, size, kind, base in parts['fields']:
        if BLOCK[0] <= va < BLOCK[1]:
            fields.append((va, size, kind, base))
            continue
        new_va = move(va, 'resolution field')
        if amap.addresses.get(va, new_va) != new_va:
            raise MapError(f'resolution field {va:#010x}: the map and its run disagree')
        fields.append((new_va, size, kind, base))
    return dict(parts, runs=sorted(runs, key=lambda r: r[1]), relocations=sorted(relocations, key=lambda r: r[1]),
                block=bytes(block), fields=sorted(fields))


def translate_hooks(hooks: list[dict], amap: AddressMap | None = None,
                    option_of=lambda h: h.get('option')) -> list[dict]:
    """The hooks for 514081, in their order, without the female talk table's."""
    amap = amap or AddressMap.load()
    return [translate_hook(h, amap) for h in hooks if option_of(h) != OPTION_NATIVE_TO_514081]


def main():
    import argparse
    parser = argparse.ArgumentParser(description='Write the module sources for build 514081.')
    parser.add_argument('--sources', type=Path, required=True,
                        help='folder for the translated copies, two levels under the project '
                             '(build/src-514081), so their includes of macos/tools still resolve')
    args = parser.parse_args()
    out = args.sources if args.sources.is_absolute() else ROOT / args.sources
    if out.resolve().parent.parent != ROOT:
        raise SystemExit(f'{args.sources}: must be two folders under the project, like src/controller-native')
    print(f'{translate_sources(out)} addresses translated into {out.relative_to(ROOT)}')


if __name__ == '__main__':
    main()
