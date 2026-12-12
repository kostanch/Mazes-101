"""Generate one offline file, including the interpreter's license."""
import base64
import sys
from pathlib import Path

target, wasm, template, header = map(Path, sys.argv[1:])
license_text = header.read_text().split('/******************************************************************************')[-1].split('*****/')[0].strip('* /\n')
html = template.read_text(encoding="utf-8")
html = html.replace('WASM_DATA', base64.b64encode(wasm.read_bytes()).decode())
target.write_text(html.replace('LUA_LICENSE', license_text), encoding="utf-8")
