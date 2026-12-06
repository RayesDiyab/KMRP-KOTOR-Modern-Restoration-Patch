#!/usr/bin/env python3
"""The crash record (src/controller-native/K1CrashRecord.cpp), built into a program that
crashes on purpose in each way the record must cope with; no game required.

Each crash runs in a folder of its own and is checked for KMRP\\logs\\kmrp-crash.log (what it
says about the exception, the place, the thread, the stack and the modules) and for a minidump
whose exception stream holds the same exception and thread. The crash with the loader lock
held must end the program at once, its record written without a minidump, which would hang."""
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall  # noqa: E402

OUT = ROOT / 'build/crash-record-check'
NAME = 'crash_record_harness.exe'


def build() -> Path:
    OUT.mkdir(parents=True, exist_ok=True)
    vc = vcvarsall()
    exe = OUT / NAME
    args = ['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/MT', '/W4', '/WX',
            '/I' + str(ROOT / 'src/controller-native'),
            str(ROOT / 'testing/regression/crash_record_harness.cpp'),
            '/Fo' + str(OUT / 'harness.obj'), '/Fe' + str(exe), '/link', 'user32.lib']
    cmd = OUT / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vc + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + subprocess.list2cmdline(args) + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)
    return exe


def crash(exe: Path, folder: Path, mode: str, code: int) -> float:
    folder.mkdir(parents=True, exist_ok=True)
    shutil.copy2(exe, folder / NAME)
    start = time.monotonic()
    result = subprocess.run([str(folder / NAME), mode], cwd=folder, timeout=120)
    took = time.monotonic() - start
    assert result.returncode & 0xFFFFFFFF == code, f'{mode}: exit code {result.returncode & 0xFFFFFFFF:08X}, not {code:08X}'
    return took


def dump_exception(path: Path) -> tuple[int, int]:
    """The thread and the exception code in a minidump's exception stream."""
    data = path.read_bytes()
    assert data[:4] == b'MDMP', f'{path.name}: not a minidump'
    streams, directory = struct.unpack_from('<II', data, 8)
    for i in range(streams):
        kind, size, rva = struct.unpack_from('<III', data, directory + 12 * i)
        if kind == 6:   # ExceptionStream: thread, alignment, then MINIDUMP_EXCEPTION
            thread, _, code = struct.unpack_from('<III', data, rva)
            return thread, code
    raise AssertionError(f'{path.name}: no exception stream')


def check(folder: Path, mode: str, code: int, expect: list[str], records: int = 1, dump: bool = True) -> str:
    logs = folder / 'KMRP/logs'
    text = (logs / 'kmrp-crash.log').read_text(encoding='utf-8')
    assert text.count('==== KMRP crash record,') == records, f'{mode}: {text.count("==== KMRP crash record,")} records'
    last = text[text.rindex('==== KMRP crash record,'):]
    assert f'({code:08X})' in last, f'{mode}: exception code missing'
    for piece in expect:
        assert piece in last, f'{mode}: "{piece}" missing from the record:\n{last}'
    assert f'.\\{NAME}' in last and 'ntdll.dll' in last, f'{mode}: module list incomplete'
    assert 'could not be written' not in last, f'{mode}: minidump failed:\n{last}'
    dumps = sorted(logs.glob('kmrp-crash-*.dmp'))
    if not dump:
        assert not dumps and 'No minidump: the crash came while the loader lock was held' in last, \
            f'{mode}: a minidump with the loader lock held:\n{last}'
        return last
    assert dumps, f'{mode}: no minidump'
    named = re.search(r'Minidump: (kmrp-crash-\d{8}-\d{6}\.dmp)', last)[1]
    assert (logs / named).exists(), f'{mode}: {named} named but not written'
    thread, dumped = dump_exception(logs / named)
    assert dumped == code, f'{mode}: minidump exception {dumped:08X}'
    assert f'Thread: {thread},' in last, f'{mode}: minidump thread {thread} is not the record\'s'
    return last


def main():
    exe = build()
    for old in OUT.joinpath('runs').glob('*'):
        shutil.rmtree(old)
    av, overflow = 0xC0000005, 0xC00000FD
    cases = [
        ('read', av, ['an access violation', 'reading 0x00000000', f'  {NAME}+0x', 'Return addresses']),
        ('write', av, ['writing 0x00000010', f'  {NAME}+0x']),
        ('thread', av, ['reading 0x00000000', f'started at 0x', f' {NAME}+0x']),
        ('overflow', overflow, ['a stack overflow']),
        ('replaced', av, ["Another module set a crash handler after KMRP's:", NAME]),
        ('chained', av, ["Another module set a crash handler after KMRP's:", NAME]),
        ('block', av, ["KMRP's engine block+0x10 (0x0086D010 in KMRP's standalone swkotor.exe)", 'KMRP\'s engine block: 0x']),
        ('execute', av, ['running code at 0x00000000', 'at 0x00000000  no memory there']),
        ('loader-lock', av, ['reading 0x00000000', f'  {NAME}+0x']),
    ]
    for mode, code, expect in cases:
        folder = OUT / 'runs' / mode
        took = crash(exe, folder, mode, code)
        record = check(folder, mode, code, expect, dump=mode != 'loader-lock')
        sizes = [p.stat().st_size for p in (folder / 'KMRP/logs').glob('*.dmp')]
        print(f'{mode}: recorded in {took:.1f} s; record {len(record)} bytes, '
              + (f'minidump {max(sizes) // 1024} KB' if sizes else 'no minidump'))
        assert took < 10, f'{mode}: {took:.1f} s to end'
        if mode == 'replaced':
            assert (folder / 'other-filter.txt').exists(), 'the handler set after KMRP\'s was not called'
        if mode == 'chained':
            # The filter from before KMRP and both set after it, each called once, though
            # each later one calls KMRP's, the filter it replaced (audit F-13).
            for name in ('before-filter.txt', 'later-filter.txt', 'last-filter.txt'):
                called = folder / name
                assert called.exists(), f'chained: {name[:-4]} was not called'
                assert called.stat().st_size == 1, f'chained: {name[:-4]} was called {called.stat().st_size} times'
        if mode == 'thread':
            main_thread = re.search(r'Thread: (\d+), started at 0x[0-9A-F]+ (\S+)', record)
            assert main_thread and main_thread[2].startswith(NAME + '+0x'), f'thread start not named:\n{record}'

    # Four crashes in one folder: four records, the newest three minidumps.
    folder = OUT / 'runs' / 'kept'
    for i in range(4):
        crash(exe, folder, 'read', av)
        time.sleep(1.1)
    check(folder, 'kept', av, [], records=4)
    dumps = sorted((folder / 'KMRP/logs').glob('kmrp-crash-*.dmp'))
    assert len(dumps) == 3, f'{len(dumps)} minidumps kept, not 3'
    print('kept: four records, three minidumps')
    print('crash record: all checks passed')


if __name__ == '__main__':
    sys.exit(main())
