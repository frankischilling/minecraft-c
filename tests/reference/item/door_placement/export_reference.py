"""Admit successful original Door captures without rebinding their executed source."""
import argparse
import json
from pathlib import Path
import shutil
import sys
sys.dont_write_bytecode = True
import packet as P
import observation as O


def write(path, value): Path(path).write_text(json.dumps(value, separators=(',', ':')) + '\n', encoding='utf-8', newline='\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--capture', type=Path, required=True)
    parser.add_argument('--activation', action='store_true')
    args = parser.parse_args(); activation = args.activation
    source = args.capture.resolve(strict=True); directory = P.HERE / 'activation' if activation else P.HERE
    captured = P.load(source / 'capture.json'); P.receipt(captured, activation)
    for name in P.originals(activation):
        path = source / P.filename(name) if P.filename(name) in ('class-names.txt', 'source-pins.json') else directory / name
        values = [v for original, v in captured['input_before_sha256'].items() if P.filename(original) == P.filename(name)]
        P.need(len(values) == 1 and P.digest(path) == values[0], 'executed producer remains immutable ' + name)
    canonical = P.HERE / 'source-pins.json'
    if activation and canonical.exists(): P.need(P.digest(source / 'source-pins.json') == P.digest(canonical), 'independent captures agree on canonical class pins')
    shutil.copyfile(source / 'source-pins.json', canonical)
    shutil.copyfile(source / 'class-names.txt', directory / 'class-names.txt')
    shutil.copyfile(source / 'capture.json', directory / 'capture-receipt.json')
    runs = []; traces = []; codes = []; outputs = {}
    for i in range(2):
        runs += [P.load(source / ('ordinary-' + str(i) + '.json')), P.load(source / ('debugger-' + str(i) + '.json'))]
        path = source / ('debugger-' + str(i)) / 'journal.jsonl'
        records = [O.loads(line) for line in path.read_text(encoding='utf-8').splitlines()]
        traces.append([v for v in records if v['event'] == 'call']); codes.append([v for v in records if v['event'] == 'code'])
        for suffix in (Path('ordinary-' + str(i) + '.stdout'), Path('debugger-' + str(i)) / 'journal.jsonl', Path('debugger-' + str(i)) / 'target.stdout', Path('debugger-' + str(i)) / 'target.stderr'): outputs[suffix.as_posix()] = P.digest(source / suffix)
    finite = {'schema': 'DOOR_ACT_FINITE_V1' if activation else 'DOOR_PLACEMENT_FINITE_V1', 'scope': O.SCOPES[activation], 'rows': [O.project(row, observed, activation) for row, observed in zip(runs[0], traces[0])], 'raw_runs': runs, 'traces': traces, 'code_runs': codes}
    write(directory / 'finite.json', finite)
    proof = {'schema': 'DOOR_ACT_PROVENANCE_V1' if activation else 'DOOR_PLACEMENT_PROVENANCE_V1', 'scope': O.SCOPES[activation], 'archive_sha256': P.JAR, 'original_sources': {n: P.digest(directory/n) for n in P.originals(activation)}, 'processing_sources': {n: P.digest(directory/n) for n in P.processing(activation)}, 'support_sources': {n:P.digest(p) for n,p in P.SUPPORT.items()}, 'finite_sha256':P.digest(directory/'finite.json'), 'capture_sha256':P.digest(directory/'capture-receipt.json'), 'raw_output_sha256':outputs}
    write(directory / 'provenance.json', proof); P.read(directory, activation)
    print('Original Door evidence admitted:', len(finite['rows']), 'calls in four VMs;', directory)


if __name__ == '__main__': main()
