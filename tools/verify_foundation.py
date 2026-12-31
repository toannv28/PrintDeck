#!/usr/bin/env python3
"""Release-only proof: unfold assets/tabs, undo documented moves/labels, compare baseline."""
from pathlib import Path
import hashlib,json,re,subprocess,sys,tempfile,shutil
root=Path(__file__).resolve().parents[1]
sk=root/'firmware/PrintDeck_V10_0_Alpha1'
audit=json.loads((root/'tools/foundation_audit.json').read_text())
base=(root/'reference/PrintDeck_V9_0_1_GPIO13/PrintDeck_V9_0_1_GPIO13.ino').read_bytes()
assert hashlib.sha256(base).hexdigest()==audit['baseline_sha256'],'baseline checksum mismatch'
assert set(audit['sections'])=={f.name for f in sk.glob('*.ino')},'unexpected sketch tabs'
assert audit['sections'][1:]==sorted(audit['sections'][1:]),'Arduino tab order mismatch'
def read(p):return p.read_bytes().decode('utf-8')
# Validate all extraction boundaries (top-level, no unclosed raw/string/comment).
token=re.compile(r'//[^\n]*|/\*[\s\S]*?\*/|(?:u8|u|U|L)?R"([^\s()\\]{0,16})\([\s\S]*?\)\1"|"(?:\\[\s\S]|[^"\\])*"|\x27(?:\\[\s\S]|[^\x27\\])*\x27|[{}]')
def braces(s):
    # Headers containing raw text count only after expansion. Directives use balanced branches here.
    n=0
    for m in token.finditer(s):
        x=m.group()
        if x=='{':n+=1
        elif x=='}':n-=1
    return n
parts=[]
for f in audit['sections']:
    s=read(sk/f)
    s=re.sub(r'^#include "(src/(?:assets|web/generated)/[^"]+)"\n',lambda m:read(sk/m[1]),s,flags=re.M)
    assert braces(s)==0,f'unbalanced braces in {f}'
    parts.append(s)
joined=''.join(parts)
for e in audit['edits']:
    assert joined.count(e['new'])==1,(e['line'],'ambiguous reverse mapping')
    joined=joined.replace(e['new'],e['original'],1)
for e in audit['labels']:
    assert joined.count(e['new'])==1,'ambiguous release label'
    joined=joined.replace(e['new'],e['old'],1)
assert joined.encode()==base,'unexpected changes to baseline firmware'
# Verify the moved implementations have the original bodies, not stubs.
cpp=read(sk/'src/core/TelemetryRules.cpp')
for e in audit['edits']:
    if e['line'] in [1158,5748]:assert e['original'] in cpp
assert len(re.findall(r'\bfreshTemp901\s*\(',cpp))==1
assert len(re.findall(r'\bfanPercent\s*\(',cpp))==1
assert 'constexpr uint32_t STALE_MS = 90000;' in read(sk/'src/core/CoreConfig.h')
# Only one main lifecycle.
assert len(re.findall(r'^void setup\(\) \{',joined,re.M))==1
assert len(re.findall(r'^void loop\(\) \{',joined,re.M))==1
print(f'PASS: {len(parts)} ordered tabs; expanded and reversed source equals {len(base)} original bytes, SHA256 {audit["baseline_sha256"]}')
subprocess.run([sys.executable,str(root/'tools/embed_web.py')],check=True)
# JS syntax check for the three real embedded pages.
if not shutil.which('node'):raise SystemExit('node is required to verify JavaScript')
with tempfile.TemporaryDirectory() as d:
    count=0
    for file in sorted((root/'web').glob('*.html')):
        for script in re.findall(r'<script(?:\s[^>]*)?>(.*?)</script>',read(file),re.S|re.I):
            count+=1
            t=Path(d)/f'{file.stem}-{count}.js';t.write_text(script)
            subprocess.run(['node','--check',str(t)],check=True)
    assert count>=3
    print(f'PASS: {count} embedded JavaScript scripts')
