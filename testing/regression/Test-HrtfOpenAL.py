#!/usr/bin/env python3
"""Headphones 3D on the real OpenAL Soft that KMRP ships (build/deps/kmrp-openal.dll, made by
tools/prepare_openal.ps1): the capability probe, then Auto, On, Off and back while a looping sound
plays with EAX, a reopen of the device with and without the request, and a 5.1 output where On
gives stereo HRTF and Off and Auto give 5.1 back (docs/eax-openal-soft.md, section 11).

It runs on OpenAL Soft's null output (ALSOFT_DRIVERS=null): nothing is played on a sound device and
nothing here is heard. OpenAL Soft also reads the player's own %APPDATA%\\alsoft.ini, which no
environment variable hides, so the test's own settings file (ALSOFT_CONF, in the build folder,
read last) sets every key that would change the result. The player's file is never written."""
from pathlib import Path
import importlib.util
import os
import subprocess

ROOT = Path(__file__).resolve().parents[2]
DLL = ROOT / 'build/deps/kmrp-openal.dll'


def load_policy_test():
    spec = importlib.util.spec_from_file_location('hrtf_policy', Path(__file__).with_name('Test-HrtfPolicy.py'))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def run(exe, out, mode, channels):
    conf = out / f'test-{channels}.ini'
    # stereo-encoding = basic: Auto is then the same on every PC (off), whatever the player's own
    # file says; On and Off are asked explicitly and override it.
    conf.write_text('[general]\nchannels = %s\nstereo-encoding = basic\n' % channels,
                    encoding='ascii')
    env = dict(os.environ, ALSOFT_DRIVERS='null', ALSOFT_CONF=str(conf), ALSOFT_LOGLEVEL='1')
    print(f'-- {mode} ({channels})', flush=True)
    subprocess.run([str(exe), mode, str(DLL)], cwd=out, env=env, check=True)


def main():
    if not DLL.is_file():
        raise SystemExit(f'{DLL} is missing: run tools/prepare_openal.ps1 (the build does)')
    out = ROOT / 'build/hrtf-openal-check'
    exe = load_policy_test().build(out)
    run(exe, out, 'openal', 'stereo')
    run(exe, out, 'openal-surround', 'surround51')


if __name__ == '__main__':
    main()
