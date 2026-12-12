"""Read the four game data blocks used by the port. Never execute DOS code."""
from pathlib import Path
import struct
import hashlib
import sys
import re

def extract(disk):
    if hashlib.sha256(disk).hexdigest() != '4df90ceba1651e4727ac8da9b2c2dc31163ebda8d99fa9cd5fa7483ec61bcf50':
        raise ValueError('Expected the 160 KiB disk image of version 1.00')
    def file(name):
        for i in range(1536, 3584, 32):
            if disk[i:i+11].decode().strip() != name:
                continue
            cluster, size = struct.unpack_from('<HI', disk, i+26)
            result = bytearray()
            while len(result) < size:
                start = (cluster+5)*512
                result.extend(disk[start:start+512])
                pair = struct.unpack_from('<H', disk, 512+cluster*3//2)[0]
                cluster = (pair >> (4*(cluster%2))) & 4095
            return result[:size]
        raise ValueError(name)
    # Index of 5-byte records, BASIC DATA statements, one-based.
    offsets = [int(n) for n in re.findall(rb'[0-9]+', file('GAME    EXE')[0xacd0:0xaede])]
    assert len(offsets) == 102 and offsets[-1] == 10390
    return {'tome':file('TOME')[:51945], 'logo':file('LOGO    BAS')[7:4007],
            'titles':file('TITLES')[:1880], 'offsets':struct.pack('<102H',*offsets)}

if __name__ == '__main__':
    dest = Path('assets/original')
    dest.mkdir(exist_ok=True, parents=True)
    for name, data in extract(Path(sys.argv[1]).read_bytes()).items():
        (dest / name).write_bytes(data)
        print(name, len(data))
