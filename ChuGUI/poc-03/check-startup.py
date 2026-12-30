"""Audit the Linux ALSA controls for the additional namespace allocation."""
from pathlib import Path
import re
import sys

for root in map(Path, sys.argv[1:]):
    print(root.name)
    status = (root / 'status.txt').read_text().splitlines()
    for trial in (1, 2):
        for case in ('off', 'empty', '0', '1', '4', 'loaded'):
            path = root / f'{trial}-{case}.log'
            log = path.read_text()
            if (f'{path.name} exit=23' not in status or 'Too many leaks' in log
                    or 'BASE_OK' not in log or 'POC_FAIL' in log):
                raise ValueError(f'Incomplete diagnostic: {path}')
            summary = re.search(r'SUMMARY: LeakSanitizer: (\d+) byte.*? in (\d+) allocation', log)
            total = count = direct = objects = 0
            sites = set()
            for block in log.split('\n\n'):
                leak = re.search(r'(Direct|Indirect) leak of (\d+) byte.*? in (\d+) object', block)
                if not leak:
                    continue
                total += int(leak[2])
                count += int(leak[3])
                if leak[1] == 'Direct' and ' in type_engine_make_context(' in block:
                    direct += int(leak[2])
                    objects += int(leak[3])
                    sites.update(re.findall(r'/chuck\+(0x[0-9a-f]+)\)', block.splitlines()[2]))
            if not summary or (total, count) != tuple(map(int, summary.groups())):
                raise ValueError(f'Partial report: {path}')
            print(trial, case, total, count, direct, objects, *sorted(sites))
