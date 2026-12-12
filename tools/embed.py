from pathlib import Path
import sys
with Path(sys.argv[1]).open('w', encoding='ascii') as out:
    for source in sys.argv[2:]:
        data = Path(source).read_bytes()
        print('static const unsigned char ' + Path(source).stem + '[] = {', file=out)
        for i in range(0, len(data), 24):
            print(','.join(map(str, data[i:i+24])) + ',', file=out)
        print('};', file=out)
