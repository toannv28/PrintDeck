#!/usr/bin/env python3
"""Emit Arduino PROGMEM fragments from editable HTML; defaults to check only."""
from pathlib import Path
import argparse
root=Path(__file__).resolve().parents[1]
target=root/'firmware/PrintDeck_V10_0_Alpha1/src/web/generated'
pages={'dashboard':('DASHBOARD_HTML','HTML'),'personalization':('PERSONAL_HTML','HTML'),'intelligence':('page87','INTEL87')}
parser=argparse.ArgumentParser()
parser.add_argument('--write',action='store_true',help='regenerate checked-in header fragments')
args=parser.parse_args()
for file,(symbol,delimiter) in pages.items():
    data=(root/'web'/f'{file}.html').read_bytes()
    closer=f'){delimiter}"'.encode()
    if closer in data: raise SystemExit(f'{file}: raw-string delimiter collision')
    new=f'    static const char {symbol}[] PROGMEM=R"{delimiter}('.encode()+data+closer+b';\n'
    path=target/f'{file}.h'
    if args.write:path.write_bytes(new)
    elif path.read_bytes()!=new:raise SystemExit(f'{path.name}: stale header; run tools/embed_web.py --write')
    print(f'{file}: {len(data)} bytes OK')
