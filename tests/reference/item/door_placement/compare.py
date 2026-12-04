"""Archive-free native Door comparison and evidence rejection controls."""
import argparse
import copy
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import sys
import tempfile
sys.dont_write_bytecode = True
import packet as P
import observation as O


def module(name, path):
    spec = importlib.util.spec_from_file_location(name, path); value = importlib.util.module_from_spec(spec); spec.loader.exec_module(value); return value


def rejected(call):
    try: call()
    except (ValueError, KeyError, TypeError): return 1
    raise ValueError('negative control was admitted')


def controls(finite, directory, activation=False):
    count = 0
    for mutate in (lambda v: v.pop(), lambda v: v[0].update(case=False), lambda v: v[0].update(step=False), lambda v: v[0]['before'].update(editing=0), lambda v: v[0]['before'].update(slot_same=1), lambda v: v[0]['before']['world_random'].__setitem__(0, '0001000000000000'), lambda v: v[0]['before']['planes'].update(blocks='x'), lambda v: v[0]['before']['stack'].update(count=True), lambda v: v[0]['before']['cells'][0].__setitem__(3, True), lambda v: v[0]['before'].update(extra=0)):
        value = copy.deepcopy(finite['raw_runs'][0]); mutate(value); count += rejected(lambda: O.raw_rows(value, directory, activation))
    captured = P.load(directory / 'capture-receipt.json')
    for mutate in (lambda v: v.update(status='PASS'), lambda v: v.update(calls_per_vm=True), lambda v: v['ordinary'][0].update(exit=True), lambda v: v['debugger'][0].update(output_overflow=True), lambda v: v['input_after_sha256'].pop(next(iter(v['input_after_sha256']))), lambda v: v['helper_after_sha256'].clear()):
        value = copy.deepcopy(captured); mutate(value); count += rejected(lambda: P.receipt(value, activation))
    pins = P.load(P.HERE / 'source-pins.json')
    for mutate in (lambda v: v.append(copy.deepcopy(v[0])), lambda v: v[0].update(sha256='0' * 64), lambda v: v.clear()):
        value = copy.deepcopy(finite['code_runs'][0]); mutate(value); count += rejected(lambda: O.code_records(value, pins, activation))
    native = copy.deepcopy(finite['rows'])
    for row in native:
        if row['pc'] is None: row['pc'] = 0
    O.compare(finite['rows'], native, activation)
    first = next(i for i, row in enumerate(native) if row['after']['events'])
    error = next(i for i, row in enumerate(native) if not row['returned'])
    for mutate in (lambda v: v.pop(), lambda v: v[0].update(case=False), lambda v: v[0].update(pc=True), lambda v: v[0].update(returned=1), lambda v: v[0].update(extra=0), lambda v: v[first]['after']['stack'].update(count=99), lambda v: v[first]['after']['planes'].update(metadata='0' * 16), lambda v: v[first]['after']['events'].reverse(), lambda v: v[first]['after'].update(editing=1), lambda v: v[first]['after']['statistics'].update(used_wood=23), lambda v: v[first]['after']['player_random'].__setitem__(0, '0000000000000000'), lambda v: v[error].update(exception='NATIVE'), lambda v: v[error].update(pc=0)):
        value = copy.deepcopy(native); mutate(value); count += rejected(lambda: O.compare(finite['rows'], value, activation))
    t = copy.deepcopy(finite['traces'][0][0]); t['call'] = False
    count += rejected(lambda: O.trace(t, finite['raw_runs'][1][0], activation))
    t = copy.deepcopy(finite['traces'][0][0]); t['events'][0]['sequence'] = False
    count += rejected(lambda: O.trace(t, finite['raw_runs'][1][0], activation))
    t = copy.deepcopy(finite['traces'][0][error]); frame = next(e['value'] for e in t['events'] if e['value']['kind'] == 'EXCEPTION')['frames'][0]; frame['pc'] = True
    count += rejected(lambda: O.trace(t, finite['raw_runs'][1][error], activation))
    return count


def main(activation=False):
    parser = argparse.ArgumentParser(description=__doc__); parser.add_argument('--executable', type=Path); parser.add_argument('--work-dir', type=Path); parser.add_argument('--self-test', action='store_true'); args = parser.parse_args()
    directory = P.HERE / 'activation' if activation else P.HERE
    finite = P.read(directory, activation); negatives = controls(finite, directory, activation); total = 25 if activation else 59
    if args.self_test:
        P.need(args.executable is None and args.work_dir is None, 'self-test arguments'); print('Door', 'activation' if activation else 'placement', 'packet:', total, 'calls, four VMs,', negatives, 'negative controls'); return
    P.need(args.executable is not None and args.work_dir is not None, 'executable and work parent required'); executable = args.executable.resolve(strict=True); parent = args.work_dir.resolve(); parent.mkdir(parents=True, exist_ok=True); output = Path(tempfile.mkdtemp(prefix='door-activation-' if activation else 'door-placement-', dir=parent))
    support_path = P.ROOT / 'tests/reference/client/player_statistics/support.py'; support = module('door_native_resources', support_path); capture = module('door_native_capture', P.SUPPORT['capture.py']); resources = output / 'resources'; support.resources_at(resources); game = output / 'game'; game.mkdir()
    inputs = [executable, support_path, *P.SUPPORT.values(), *[directory/n for n in (*P.originals(activation), *P.processing(activation))], directory/'provenance.json', directory/'finite.json', directory/'capture-receipt.json', *[p for p in sorted(resources.rglob('*')) if p.is_file()]]
    def fingerprint(path):
        if path != executable: return P.digest(path)
        result = hashlib.sha256()
        with path.open('rb') as stream:
            for block in iter(lambda: stream.read(1024 * 1024), b''): result.update(block)
        return result.hexdigest()
    before = {str(p):fingerprint(p) for p in inputs}; report = {'schema':'DOOR_ACT_COMPARISON_V1' if activation else 'DOOR_PLACEMENT_COMPARISON_V1', 'status':'FAIL', 'input_before_sha256':before, 'negative_controls':negatives}
    try:
        command = [str(executable),str(resources),str(game),str(directory/'profiles.tsv')] + (['activation'] if activation else [])
        receipt = capture.capture(command, output, 'native', 180, os.environ.copy(), game); report['native'] = receipt; capture.require_success(receipt, empty_stderr=True)
        stdout = (output/receipt['stdout_file']).read_text(encoding='utf-8'); prefix = 'DOOR_ACT_NATIVE ' if activation else 'DOOR_NATIVE '; observed = [O.loads(line[len(prefix):]) for line in stdout.splitlines() if line.startswith(prefix)]; O.compare(finite['rows'], observed, activation)
        report.update(status='PASS', calls=total, completed_calls=sum(r['returned'] for r in finite['rows']), exception_prefixes=sum(not r['returned'] for r in finite['rows']), scope=O.SCOPES[activation] + ' Native projection compares selected cells, complete plane FNV words, editing/remote, Stack/aliases, three Randoms, selected statistics, ordered callbacks and actual exception/caller prefixes. SHA256 planes, full statistic maps, light queue, World counts and Chunk dirty remain original-only; normal diagnostic PCs remain unpaired.')
    finally:
        report['input_after_sha256'] = {str(p):fingerprint(p) for p in inputs}; unchanged = before == report['input_after_sha256']
        if not unchanged: report['status'] = 'FAIL'
        (output/'comparison.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n'); P.need(unchanged,'executed comparison inputs stay unchanged')
    print('Original/native Door', 'activation' if activation else 'placement', ':', total, 'calls;', negatives, 'negative controls; report='+str(output/'comparison.json'))


if __name__ == '__main__': main()
