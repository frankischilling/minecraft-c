"""Export immutable original Iron Door pulse evidence without the client archive."""

import argparse
import json
from pathlib import Path
import shutil
import sys

sys.dont_write_bytecode = True
import packet as P


def write(path, value):
    path.write_text(json.dumps(value, separators=(',', ':')) + '\n', encoding='utf-8', newline='\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--capture', type=Path, required=True)
    args = parser.parse_args()
    source = args.capture.resolve(strict=True)
    captured = P.load(source / 'capture.json')
    P.receipt(captured)
    originals = {name: P.digest(P.ROOT / name) for name in P.ORIGINAL}
    for name, pin in originals.items():
        P.captured_source(captured, name, pin)
    for name in ('class-names.txt', 'source-pins.json'):
        shutil.copyfile(source / name, P.HERE / name)
    shutil.copyfile(source / 'capture.json', P.HERE / 'capture-receipt.json')
    runs = []
    traces = []
    codes = []
    outputs = {}
    for i in range(2):
        runs += [
            P.load(source / ('ordinary-' + str(i) + '.json')),
            P.load(source / ('debugger-' + str(i) + '.json')),
        ]
        records = [
            P.loads(line)
            for line in (source / ('debugger-' + str(i)) / 'journal.jsonl')
            .read_text(encoding='utf-8')
            .splitlines()
        ]
        traces.append([v for v in records if v['event'] == 'call'])
        codes.append([v for v in records if v['event'] == 'code'])
        for relative in (
            Path('ordinary-' + str(i) + '.stdout'),
            Path('debugger-' + str(i)) / 'journal.jsonl',
            Path('debugger-' + str(i)) / 'target.stdout',
            Path('debugger-' + str(i)) / 'target.stderr',
        ):
            outputs[relative.as_posix()] = P.digest(source / relative)
    finite = {
        'schema': 'IRON_DOOR_PULSE_FINITE_V1',
        'scope': P.SCOPE,
        'rows': P.projected(runs[0], traces[0]),
        'raw_runs': runs,
        'traces': traces,
        'code_runs': codes,
    }
    write(P.HERE / 'finite.json', finite)
    proof = {
        'schema': 'IRON_DOOR_PULSE_PROVENANCE_V1',
        'scope': P.SCOPE,
        'archive_sha256': P.O.JAR,
        'original_sources': originals,
        'processing_sources': {n: P.digest(P.ROOT / n) for n in P.PROCESSING},
        'generated_sources': {
            n: P.digest(P.HERE / n) for n in ('class-names.txt', 'source-pins.json')
        },
        'capture_sha256': P.digest(P.HERE / 'capture-receipt.json'),
        'finite_sha256': P.digest(P.HERE / 'finite.json'),
        'raw_output_sha256': outputs,
    }
    write(P.HERE / 'provenance.json', proof)
    P.read()
    print('Original Iron Door pulse admitted: eight calls in four fresh VMs;', P.HERE)


if __name__ == '__main__':
    main()
