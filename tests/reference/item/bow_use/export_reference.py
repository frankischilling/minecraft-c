"""Retain successful original Bow observations without rebinding their producer."""
import argparse
import json
from pathlib import Path
import shutil
import sys

sys.dont_write_bytecode = True
import packet as P
from observation import compact_trace, project


def write(path, value):
    Path(path).write_text(json.dumps(value, separators=(',', ':')) + '\n', encoding='utf-8', newline='\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--capture', type=Path, required=True)
    args = parser.parse_args(); source = args.capture.resolve(strict=True)
    captured = P.load(source / 'capture.json'); P.receipt(captured)
    for name in P.ORIGINAL:
        path = source / name if name in ('class-names.txt', 'source-pins.json') else P.HERE / name
        actual = [pin for original, pin in captured['input_before_sha256'].items() if P.filename(original) == name]
        P.need(len(actual) == 1 and P.digest(path) == actual[0], 'executed producer remains exact ' + name)
    for name in ('class-names.txt', 'source-pins.json'): shutil.copyfile(source / name, P.HERE / name)
    shutil.copyfile(source / 'capture.json', P.HERE / 'capture-receipt.json')
    runs = []; traces = []; codes = []; outputs = {}
    for index in range(2):
        runs.append(P.load(source / ('ordinary-' + str(index) + '.json')))
        runs.append(P.load(source / ('debugger-' + str(index) + '.json')))
        path = source / ('debugger-' + str(index)) / 'journal.jsonl'
        records = [P.loads(line) for line in path.read_text(encoding='utf-8').splitlines()]
        traces.append([compact_trace(item) for item in records if item['event'] == 'call'])
        codes.append([item for item in records if item['event'] == 'code'])
        for stem in (Path('ordinary-' + str(index) + '.stdout'), Path('debugger-' + str(index)) / 'journal.jsonl',
                     Path('debugger-' + str(index)) / 'target.stdout', Path('debugger-' + str(index)) / 'target.stderr'):
            outputs[stem.as_posix()] = P.digest(source / stem)
    finite = {'schema': 'BOW_USE_FINITE_V1', 'scope': P.SCOPE,
              'rows': [project(row, trace) for row, trace in zip(runs[0], traces[0])], 'raw_runs': runs, 'traces': traces, 'code_runs': codes}
    write(P.HERE / 'finite.json', finite)
    proof = {'schema': 'BOW_USE_PROVENANCE_V1', 'scope': P.SCOPE, 'archive_sha256': P.JAR,
             'original_sources': {name: P.digest(P.HERE / name) for name in P.ORIGINAL},
             'processing_sources': {name: P.digest(P.HERE / name) for name in P.PROCESSING},
             'support_sources': {name: P.digest(path) for name, path in P.SUPPORT.items()},
             'finite_sha256': P.digest(P.HERE / 'finite.json'), 'capture_sha256': P.digest(P.HERE / 'capture-receipt.json'),
             'raw_output_sha256': outputs}
    write(P.HERE / 'provenance.json', proof)
    P.read()
    print('Original Bow finite evidence: 28 calls, four fresh VMs, two passive constructor receipts per profile')


if __name__ == '__main__': main()
