# SPDX-License-Identifier: MIT
import csv
import sys
from pathlib import Path
from statistics import median

data = Path(sys.argv[1])
groups = {}
for row in csv.DictReader(data.open()):
    key = (row['pattern'], int(row['step']), int(row['widgets']), row['route'])
    groups.setdefault(key, []).append(row)
with data.with_name('summary.csv').open('w') as f:
    table = csv.writer(f, lineterminator='\n')
    table.writerow(('pattern', 'step', 'widgets', 'per_widget', 'route', 'ns_median', 'ns_min', 'ns_max', 'relative_to_switch', 'ms_per_5000', 'attach_us'))
    for (pattern, step, widgets, route), batch in groups.items():
        assert sorted(int(x['round']) for x in batch) == list(range(9))
        times = [float(x['ns_per_event']) for x in batch]
        base = median(float(x['ns_per_event']) for x in groups[pattern, step, widgets, 'switch'])
        mid = median(times)
        setup = median(float(x['attach_us']) for x in batch)
        table.writerow([pattern, step, widgets, 5000 // widgets, route, round(mid, 2),
                        round(min(times), 2), round(max(times), 2), round(mid / base, 3),
                        round(mid * 5000 / 1e6, 5), setup])
assert len(groups) == 51, len(groups)
buckets = {}
for row in csv.DictReader(data.with_name('buckets.csv').open()):
    key = int(row['buckets']), int(row['bytes'])
    buckets.setdefault(key, []).append(float(row['ns_per_event']))
assert len(buckets) == 9
with data.with_name('bucket_summary.csv').open('w') as f:
    table = csv.writer(f, lineterminator='\n')
    table.writerow(('buckets', 'bytes', 'mean_nodes', 'ns_median', 'ns_min', 'ns_max'))
    for (n, size), times in sorted(buckets.items()):
        assert len(times) == 9
        q, r = divmod(5000, n)
        visited = ((n - r) * q * q + r * (q + 1) ** 2) / 5000
        table.writerow([n, size, visited, round(median(times), 2),
                        round(min(times), 2), round(max(times), 2)])
