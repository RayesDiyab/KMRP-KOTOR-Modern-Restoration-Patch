#!/usr/bin/env python3
"""Compile and run KMRP Reverb's measuring thread (src/controller-native/K1JobQueue.h, the code
the module compiles): jobs in order and one at a time, one thread for many callers, a thread
Windows refuses (RV-4: the job kept, nothing thrown, tried again), a job that throws, no lost
wake-up, no deadlock with the lock the game's thread holds while queueing; no game
(docs/audio-audit-1.6.1.md)."""
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall  # noqa: E402


def main():
    out = ROOT / 'build/job-queue-check'
    out.mkdir(parents=True, exist_ok=True)
    vc = vcvarsall()
    exe = out / 'job-queue.exe'
    args = ['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/W4', '/WX',
            str(ROOT / 'testing/regression/job_queue_harness.cpp'),
            '/Fo' + str(out / 'harness.obj'), '/Fe' + str(exe), 'kernel32.lib']
    cmd = out / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vc + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + subprocess.list2cmdline(args) + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)
    subprocess.run([str(exe)], cwd=out, check=True)


if __name__ == '__main__':
    main()
