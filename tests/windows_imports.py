# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
Checks that the Windows binaries need no DLL that Windows does not come with.

Up to v1.18.2 the plugin and the Standalone imported Microsoft's Visual C++ runtime
(VCRUNTIME140.dll, VCRUNTIME140_1.dll, MSVCP140.dll), which the installer did not
bring: on a PC where no other program had installed it, neither could start (#210).
A build machine always has that runtime, so no other test notices.

Reads the import and delay-import tables of each file (the PE format, standard
library only, so it runs on any system) and fails if one names a DLL of the Visual
C++ Redistributable or a debug runtime. The Universal CRT (api-ms-win-crt-*,
ucrtbase.dll) is part of Windows 10 and 11 and is allowed.

    python tests/windows_imports.py NeonSynth.vst3 NeonSynth.exe

A .vst3 bundle folder stands for the binaries inside it. Exits non-zero, naming the
file and the DLLs, if any is found, or if a file cannot be read as a PE binary.
"""
import re
import struct
import sys
from pathlib import Path

# Every DLL family of the Visual C++ Redistributable (msvcp140_1, vcomp140, ...), and ucrtbased.
NOT_IN_WINDOWS = re.compile(r"(vcruntime|msvcp|msvcr|concrt|vccorlib|vcamp|vcomp|mfc|mfcm)\d+\w*\.dll|ucrtbased\.dll", re.I)

IMPORT, DELAY_IMPORT = 1, 13                       # indices in the PE data directory
DESCRIPTOR = {IMPORT: (20, 12), DELAY_IMPORT: (32, 4)}   # entry size, offset of the DLL name's address


def imported_dlls(path):
    """The DLL names in a 64-bit PE file's import and delay-import tables."""
    data = path.read_bytes()
    if data[:2] != b"MZ":
        raise ValueError("not a Windows binary")
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise ValueError("not a Windows binary")
    section_count, optional_size = struct.unpack_from("<H12xH", data, pe + 6)
    optional = pe + 24
    if struct.unpack_from("<H", data, optional)[0] != 0x20B:
        raise ValueError("not a 64-bit binary")
    directory_count = struct.unpack_from("<I", data, optional + 108)[0]
    sections = [struct.unpack_from("<4I", data, optional + optional_size + 40 * i + 8)
                for i in range(section_count)]     # virtual size, address, raw size, file offset

    def file_offset(address):
        for virtual_size, start, raw_size, raw in sections:
            if start <= address < start + max(virtual_size, raw_size):
                return raw + address - start
        raise ValueError(f"address {address:#x} is in no section")

    names = []
    for index, (size, name_field) in DESCRIPTOR.items():
        address = struct.unpack_from("<I", data, optional + 112 + 8 * index)[0] if index < directory_count else 0
        if not address:
            continue
        entry = file_offset(address)
        while name := struct.unpack_from("<I", data, entry + name_field)[0]:   # an empty entry ends the table
            start = file_offset(name)
            names.append(data[start:data.index(b"\0", start)].decode("ascii"))
            entry += size
    if not names:
        raise ValueError("no imports found")       # every real program imports KERNEL32.dll
    return names


def binaries(path):
    if not path.is_dir():
        return [path]
    found = sorted(p for p in path.rglob("*") if p.is_file() and p.suffix.lower() in (".vst3", ".dll", ".exe"))
    if not found:
        raise ValueError("no binary in this folder")
    return found


def main(arguments):
    if not arguments:
        sys.exit("usage: python tests/windows_imports.py FILE_OR_BUNDLE...")
    failed = False
    for argument in map(Path, arguments):
        try:
            for path in binaries(argument):
                names = imported_dlls(path)
                missing = [n for n in names if NOT_IN_WINDOWS.fullmatch(n)]
                failed |= bool(missing)
                print(f"{path}: " + (f"FAIL, needs {', '.join(missing)}, which Windows does not come with"
                                     if missing else f"ok, {len(names)} DLLs, all part of Windows 10 and 11"))
        except (OSError, ValueError, struct.error) as error:
            failed = True
            print(f"{argument}: FAIL, {error}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
