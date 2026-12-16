"""Read-only IL2CPP evidence helper. Requires pefile and capstone.

Usage: python il2cpp-review.py EXE DUMP {asm,class,xrefs} RVA
RVA accepts Python integer notation. No process attachment or binary writes.
"""
import argparse
import bisect
import pathlib
import re
import struct

import capstone
import pefile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe')
    parser.add_argument('dump')
    parser.add_argument('mode', choices=['asm', 'class', 'xrefs'])
    parser.add_argument('rva', type=lambda value: int(value, 0))
    args = parser.parse_args()
    dump = pathlib.Path(args.dump).read_text(encoding='utf-8-sig')
    methods = {}
    for line in dump.splitlines():
        match = re.search(r'RVA: (0x[0-9A-Fa-f]+)', line)
        if match:
            methods.setdefault(int(match[1], 16), []).append(line.strip())
    addresses = sorted(methods)
    if args.mode == 'class':
        for block in dump.split('// Namespace:'):
            if re.search(r'RVA: 0x0*' + f'{args.rva:X}' + r' ', block, re.I):
                print(block)
        return
    pe = pefile.PE(args.exe, fast_load=True)
    if args.mode == 'asm':
        index = bisect.bisect_right(addresses, args.rva)
        end = min(addresses[index], args.rva + 0x2000) if index < len(addresses) else args.rva + 0x1000
        decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        for instruction in decoder.disasm(pe.get_data(args.rva, end - args.rva), args.rva):
            print(f'{instruction.address:#x}: {instruction.mnemonic} {instruction.op_str}')
        return
    for section in pe.sections:
        if not section.Characteristics & 0x20000000:
            continue
        data = section.get_data()
        for match in re.finditer(b'[\xe8\xe9]', data):
            offset = match.start()
            if offset + 5 > len(data):
                continue
            site = section.VirtualAddress + offset
            if site + 5 + struct.unpack_from('<i', data, offset + 1)[0] != args.rva:
                continue
            index = bisect.bisect_right(addresses, site) - 1
            owner = addresses[index] if index >= 0 else 0
            print(f'{site:#x} candidate relative branch; owner {owner:#x}: {methods.get(owner)}')
    # Candidates may be bytes inside another instruction; verify with disassembly.


if __name__ == '__main__':
    main()
