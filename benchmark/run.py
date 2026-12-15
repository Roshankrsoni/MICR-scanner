"""Evaluate the shipped auto reader without retraining or writing images or predictions."""
import argparse
from collections import Counter, defaultdict
import hashlib
import json
import math
from pathlib import Path
import platform
import subprocess
from PIL import Image, ImageDraw, ImageFilter, ImageOps

BUILD = Path('build')
DEMOS = {
    'US': ('T021000021T 00341234U 1088', dict(routingNumber='021000021',
            accountNumber='00341234', chequeNumber='1088')),
    'CA': ('U243U T00005D123T 123D456D7U', dict(chequeNumber='243', branchNumber='00005',
            institutionNumber='123', accountNumber='123-456-7')),
    'IN': ('U013456U 600028013T 000032U 10', dict(chequeNumber='013456', micrCode='600028013',
            accountField='000032', transactionCode='10')),
}
COUNTRIES = {'US', 'CA', 'IN', 'FR', 'AU', 'IL', 'AE', 'KW'}
FIELDS = set('routingNumber chequeNumber accountNumber branchNumber institutionNumber '
             'transitNumber accountField transactionCode micrCode bankCode cityCode branchCode '
             'sortCode bsb bankZone accountZone amountField amountFieldINRPaise'.split())


def clean(raw):
    return ''.join(raw.split())


def synthetic():
    for path in sorted(Path('training/unseen').glob('*.tif')):
        label = clean(path.with_suffix('.txt').read_text()).translate(str.maketrans('ABCD', 'TAUD'))
        line = Image.open(path).convert('L')
        width = line.width + 120
        height = max(280, width * 2 // 5)
        base = Image.new('L', (width, height), 255)
        base.paste(line, (60, height * 4 // 5 - line.height // 2))
        yield 'Original strips', base, label, {}
        yield 'Rotated 3 degrees', base.rotate(3, Image.Resampling.BICUBIC, fillcolor=255), label, {}
        yield 'Blur 1.2 px', base.filter(ImageFilter.GaussianBlur(1.2)), label, {}
        yield 'Low contrast', base.point(lambda x: 98 + x * .4), label, {}
        yield 'Half resolution', base.resize((width // 2, height // 2), Image.Resampling.LANCZOS), label, {}
    for country, (label, fields) in DEMOS.items():
        yield 'Demo ' + country, Image.open('demo/assets/' + country + '.png').convert('L'), clean(label), fields
    for i in range(12):
        img = Image.new('L', (960, 400), 255 - i * 4)
        draw = ImageDraw.Draw(img)
        if i % 3:
            draw.line((45, 295, 910, 295), 30, width=i)
        if i % 3 == 2:
            draw.text((60, 310), 'Invoice 00004567   Amount 1000.00', fill=0, font_size=20+i)
        yield 'No MICR', img, '', {}


def private(path):
    seen = set()
    for n, line in enumerate(path.read_text().splitlines(), 1):
        row = json.loads(line)
        raw, fields = row.get('raw'), row.get('fields', {})
        if (row['country'] not in COUNTRIES or not isinstance(fields, dict)
                or not set(fields) <= FIELDS or not all(isinstance(v, str) and v.strip() for v in fields.values())
                or (raw is None and not fields) or (raw is not None and not isinstance(raw, str))
                or (raw is not None and not clean(raw) and (raw or fields))):
            raise ValueError(f'Invalid reference at line {n}')
        with Image.open(path.parent / row['image']) as original:
            img = ImageOps.exif_transpose(original).convert('L')
        digest = hashlib.sha256(img.tobytes()).digest()
        if digest in seen:
            raise ValueError(f'Duplicate image at line {n}')
        seen.add(digest)
        img.thumbnail((2400, 2400))
        yield row['country'], img, clean(raw) if raw is not None else None, fields


def edits(expected, actual):
    # Minimum edit distance with a deterministic alignment for the error counts.
    d = [list(range(len(actual) + 1))]
    for i, x in enumerate(expected, 1):
        d.append([i])
        for j, y in enumerate(actual, 1):
            d[i].append(min(d[i-1][j-1] + (x != y), d[i-1][j]+1, d[i][j-1]+1))
    i, j = len(expected), len(actual)
    while i or j:
        if i and j and d[i][j] == d[i-1][j-1] + (expected[i-1] != actual[j-1]):
            i, j = i-1, j-1
            if expected[i] != actual[j]:
                yield expected[i] + ' → ' + actual[j]
        elif i and d[i][j] == d[i-1][j]+1:
            i -= 1
            yield expected[i] + ' → ∅'
        else:
            j -= 1
            yield '∅ → ' + actual[j]


class Metrics:
    def __init__(self):
        self.count = Counter()
        self.errors = Counter()
        self.fields = defaultdict(Counter)
        self.ms = []

    def record(self, expected, fields, result, elapsed):
        self.ms.append(elapsed)
        actual = clean(result['raw'])
        c = self.count
        c['images'] += 1
        c[result['status']] += 1
        if expected == '':
            c['negatives'] += 1
            c['falsePositives'] += bool(actual)
            return
        c['positives'] += 1
        c['detected'] += bool(actual)
        if expected:
            c['lines'] += 1
            c['exact'] += actual == expected
            c['characters'] += len(expected)
            self.errors.update(edits(expected, actual))
        if fields:
            c['labelledForms'] += 1
            c['allFields'] += all(result.get(k) == v for k, v in fields.items())
            for k, v in fields.items():
                self.fields[k]['tested'] += 1
                self.fields[k]['correct'] += result.get(k) == v

    def summary(self):
        times = sorted(self.ms)
        c = self.count
        return dict(c, errors=dict(self.errors.most_common()), fields=dict(self.fields),
                    characterErrorRate=sum(self.errors.values()) / c['characters'] if c['characters'] else None,
                    **{f'p{p}Ms': round(times[math.ceil(len(times)*p/100)-1], 2) for p in (50, 95)})


def evaluate(rows):
    groups = defaultdict(Metrics)
    with subprocess.Popen([str(BUILD / 'bench-reader')], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as proc:
        try:
            for group, image, raw, fields in rows:
                proc.stdin.write(f'{image.width} {image.height}\n'.encode() + image.tobytes())
                proc.stdin.flush()
                ms, response = proc.stdout.readline().split(b' ', 1)
                for key in ('All', group):
                    groups[key].record(raw, fields, json.loads(response), float(ms))
        finally:
            proc.stdin.close()
        if proc.wait() or not groups:
            raise RuntimeError('Reader failed or dataset was empty')
    return {k: v.summary() for k, v in groups.items()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest', type=Path, help='Private JSONL, one labelled image per line')
    args = parser.parse_args()
    BUILD.mkdir(exist_ok=True)
    subprocess.run(['c++', '-std=c++17', '-O2', '-Icpp', 'benchmark/reader.cpp',
                    '-o', str(BUILD / 'bench-reader')], check=True)
    data = evaluate(private(args.manifest) if args.manifest else synthetic())
    name = 'private' if args.manifest else 'synthetic'
    version = json.loads(Path('package.json').read_text())['version']
    report = dict(dataset=name, version=version, host=platform.system() + ' ' + platform.machine(), groups=data)
    payload = json.dumps(report, indent=2)
    out = BUILD / ('benchmark-' + name)
    out.with_suffix('.json').write_text(payload + '\n')
    template = Path('benchmark/report.html').read_text()
    out.with_suffix('.html').write_text(template.replace('/*DATA*/', payload.replace('<', r'\u003c')))
    print(out.with_suffix('.html'))
    for group, m in data.items():
        print(group, ' | '.join(f"{key} {m[key]}/{m[total]}" for key, total in
              [('exact', 'lines'), ('detected', 'positives'), ('allFields', 'labelledForms'),
               ('falsePositives', 'negatives')] if total in m), f"| p95 {m['p95Ms']} ms")
    if not args.manifest:
        for group, limits in json.loads(Path('benchmark/baseline.json').read_text()).items():
            for key, value in limits.items():
                actual = data[group][key]
                if ((key in ('lines', 'negatives', 'labelledForms') and actual != value)
                        or (actual > value if key == 'falsePositives' else actual < value)):
                    raise SystemExit(f'{group} {key}: got {actual}, baseline {value}')


if __name__ == '__main__':
    main()
