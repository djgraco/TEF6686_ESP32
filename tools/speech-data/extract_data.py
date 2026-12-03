from pathlib import Path
import hashlib
import json
import re
import sys

header, manifest, output = map(Path, sys.argv[1:])
arrays = dict(re.findall(
    r'static const unsigned char (speech_\w+)\[\] PROGMEM = \{\n(.*?)\n\};',
    header.read_text(), re.S))
for entry in json.loads(manifest.read_text())['files']:
    tag = entry['path'].removeprefix('/mem/data/').replace('/', '_').replace('!', '')
    data = bytes.fromhex(''.join(re.findall(r'0x([\da-f]{2})', arrays['speech_' + tag])))
    assert hashlib.sha256(data).hexdigest() == entry['sha256'], tag
    slot = output / entry['source_file']
    slot.parent.mkdir(parents=True, exist_ok=True)
    slot.write_bytes(data)
