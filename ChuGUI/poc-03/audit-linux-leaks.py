"""Compare complete LSan reports from compare-linux-leaks.sh by allocation site."""
from collections import Counter
from pathlib import Path
import re
import sys


def report(path):
    text = path.read_text()
    sites = Counter()
    for block in text.split('\n\n'):
        leak = re.search(r'(Direct|Indirect) leak of (\d+) byte.*? in (\d+) object', block)
        if not leak:
            continue
        frame = re.search(r'    #1 0x[0-9a-f]+ (.+)', block)
        if not frame:
            raise ValueError(f'No caller in {path}')
        label = frame[1].split(' (BuildId:')[0].strip()
        offset = re.search(r'\(([^()]+\+0x[0-9a-f]+)\)', label)
        key = (leak[1], Path(offset[1]).name if offset else label)
        sites[key, 'bytes'] += int(leak[2])
        sites[key, 'objects'] += int(leak[3])
    totals = [sum(v for (_, unit), v in sites.items() if unit == u)
              for u in ('bytes', 'objects')]
    summary = re.search(r'SUMMARY: LeakSanitizer: (\d+) byte.*? in (\d+) allocation', text)
    if totals != (list(map(int, summary.groups())) if summary else [0, 0]):
        raise ValueError(f'Incomplete accounting in {path}')
    print(path.stem, *totals, 'fd', sorted(set(re.findall(r'fd=(\d+)', text))))
    return sites


root = Path(sys.argv[1])
if 'MEASUREMENTS_COMPLETE' not in (root/'summary.log').read_text():
    raise ValueError('unfinished series')
reports = {f.stem: report(f) for f in sorted(root.glob('*.log')) if f.name != 'summary.log'}
pairs = [('bare', 'loaded'), ('loaded', 'control-0'), ('control-0', 'event-0')]
for mode in ('control', 'event'):
    pairs.extend((mode+'-0', f'{mode}-{n}') for n in (1, 100, 300))
for a, b in pairs:
    delta = reports[b].copy()
    delta.subtract(reports[a])
    print(a, '->', b, [(key, v) for key, v in delta.items() if v])
