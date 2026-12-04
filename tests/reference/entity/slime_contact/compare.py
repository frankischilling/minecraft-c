"""Compare the native Slime contact transport against the finite original packet."""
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
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
sys.path.insert(0, str(HERE))
import packet as P


def difference(a, b, path=''):
    if type(a) is not type(b): return path + ': type'
    if isinstance(a, dict):
        if a.keys() != b.keys(): return path + ': keys'
        for key in a:
            value = difference(a[key], b[key], path + '/' + key)
            if value is not None: return value
    elif isinstance(a, list):
        if len(a) != len(b): return path + ': length'
        for i, (left, right) in enumerate(zip(a, b)):
            value = difference(left, right, path + '/' + str(i))
            if value is not None: return value
    elif a != b: return path + ': ' + repr(a) + ' != ' + repr(b)
    return None


def controls(reference):
    """Reject type coercion, missing calls, malformed state, and stale proof."""
    count = 0
    for mutate in (
        lambda rows: rows.pop(),
        lambda rows: rows[0].update(case=False),
        lambda rows: rows[0].update(step=False),
        lambda rows: rows[0]['before'].update(health=True),
        lambda rows: rows[0]['before']['slime']['random'].__setitem__(0, '0001000000000000'),
        lambda rows: rows[0]['before']['slime'].update(removed=0),
        lambda rows: rows[0]['before'].update(extra=0),
        lambda rows: rows[17].update(exception_frames=[]),
    ):
        value = copy.deepcopy(reference['rows']); mutate(value)
        try: P.validate_rows(value)
        except ValueError: count += 1
        else: raise ValueError('invalid packet admitted by control')
    proof = P.load(HERE / 'provenance.json')
    for key, value in (('rows_per_vm', True), ('exceptions_per_vm', 7), ('vm_modes', ['default', 'default']),
                       ('input_unchanged', False), ('helpers_unchanged', 1), ('finite_sha256', '0')):
        altered = copy.deepcopy(proof); altered[key] = value
        try: P.provenance(altered)
        except ValueError: count += 1
        else: raise ValueError('invalid provenance admitted by control')
    base = reference['rows'][2]
    for key in ('health', 'idle', 'hurt_resistance', 'previous_damage'):
        altered = copy.deepcopy(base); altered['after'][key] += 1
        P.require(difference(base, altered) is not None, 'state comparison field control'); count += 1
    for mutate in (
        lambda row: row['after']['slime']['random'].__setitem__(0, '0000000000000000'),
        lambda row: row['after']['player']['motion'].__setitem__(0, '0000000000000000'),
        lambda row: row['after']['sounds'][1].update(pitch='00000000'),
        lambda row: row['after']['statistics']['total'][0].__setitem__(1, 0),
        lambda row: row['after']['slime'].update(world_same=1),
    ):
        altered = copy.deepcopy(base); mutate(altered)
        P.require(difference(base, altered) is not None, 'nested comparison control'); count += 1
    native = []
    for row in reference['rows']:
        completed = row['exception'] == 'NONE'
        callback = row['case'] in (18, 30)
        native.append({'case': row['case'], 'step': row['step'], 'before': projection(row['before']), 'after': projection(row['after']),
                       'returned': completed, 'status': 0 if completed else 6 if callback else 10,
                       'uw_pc': 1 if completed else {17: 55, 18: 71, 19: 12, 20: 12, 21: 37, 22: 37, 29: 71, 30: 37}[row['case']],
                       'exception': 'IO' if callback else row['exception']})
    compare(reference, native)
    for mutate in (
        lambda value: value.pop(),
        lambda value: value[0].update(case=False),
        lambda value: value[0].update(returned=False),
        lambda value: value[0].update(status=False),
        lambda value: value[0].update(uw_pc=True),
        lambda value: value[0].update(extra=0),
        lambda value: value[17].update(exception='NONE'),
        lambda value: value[17].update(uw_pc=71),
        lambda value: value[17].update(status=6),
        lambda value: value[18].update(exception='java/lang/IllegalStateException'),
        lambda value: value[2]['after']['slime']['random'].__setitem__(0, '0000000000000000'),
        lambda value: value[2]['after']['sounds'].reverse(),
        lambda value: value[2]['after'].update(stat2021=True),
    ):
        altered = copy.deepcopy(native); mutate(altered)
        try: compare(reference, altered)
        except ValueError: count += 1
        else: raise ValueError('invalid native transport admitted by control')
    return count


def rows(stdout):
    return [P.loads(line[len('SLIME_HARMFUL '):]) for line in stdout.splitlines() if line.startswith('SLIME_HARMFUL ')]


def projection(value):
    result = copy.deepcopy(value)
    statistics = result.pop('statistics')
    for name in ('size', 'math_random', 'world_counts'): result.pop(name)
    result['stat2021'] = dict(statistics['total']).get(2021, 0)
    return result


def compare(reference, observed):
    P.require(type(observed) is list and len(observed) == len(reference['rows']) == 32, 'native row inventory')
    for original, native in zip(reference['rows'], observed):
        P.require(type(native) is dict and set(native) == {'case', 'step', 'before', 'after', 'returned', 'status', 'uw_pc', 'exception'} and
                  type(native.get('case')) is int and native['case'] == original['case'] and
                  type(native.get('step')) is int and native['step'] == original['step'], 'native ordered call identity')
        completed = original['exception'] == 'NONE'
        P.require(type(native['returned']) is bool and native['returned'] == completed and type(native['status']) is int and
                  native['status'] == (0 if completed else 6 if original['case'] in (18, 30) else 10), 'actual native completion status')
        # The authored native World adapter returns an IO status instead of
        # throwing Java IllegalStateException. Those two observer cases compare
        # interruption location and completed state, without equating exceptions.
        exception = 'IO' if original['case'] in (18, 30) else original['exception']
        P.require(type(native['exception']) is str and native['exception'] == exception, 'source exception or explicit adapter boundary')
        P.require(type(native['uw_pc']) is int and 0 <= native['uw_pc'] <= 75, 'UW caller location')
        if not completed:
            P.require(native['uw_pc'] == {17: 55, 18: 71, 19: 12, 20: 12, 21: 37, 22: 37, 29: 71, 30: 37}[original['case']],
                      'actual interrupted UW call site')
        for name in ('before', 'after'):
            mismatch = difference(projection(original[name]), native[name])
            P.require(mismatch is None, 'Slime case ' + str(original['case']) + ' step ' + str(original['step']) + ' ' + name + str(mismatch))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--executable', type=Path)
    parser.add_argument('--self-test', action='store_true')
    dest = parser.add_mutually_exclusive_group()
    dest.add_argument('--output', type=Path)
    dest.add_argument('--temporary-output', action='store_true')
    dest.add_argument('--work-dir', type=Path)
    args = parser.parse_args()
    reference = P.read_reference(); negative = controls(reference)
    if args.self_test:
        P.require(args.executable is None and args.output is None and not args.temporary_output and args.work_dir is None, 'self-test arguments')
        print('Slime original packet:', len(reference['rows']), 'calls;', negative, 'negative controls')
        return
    P.require(args.executable is not None and (args.output is not None or args.temporary_output or args.work_dir is not None), 'executable and isolated output required')
    executable = args.executable.resolve(strict=True)
    if args.work_dir is not None:
        parent = args.work_dir.resolve(); parent.mkdir(parents=True, exist_ok=True)
        output = Path(tempfile.mkdtemp(prefix='slime-contact-comparison-', dir=parent))
    else:
        private = (ROOT / '.local').resolve(); private.mkdir(exist_ok=True)
        output = Path(tempfile.mkdtemp(prefix='slime-contact-comparison-', dir=private)) if args.temporary_output else args.output.resolve()
    if args.output is not None:
        P.require(output.is_relative_to(private) and output != private and not output.exists(), 'new private output required')
        output.mkdir(parents=True)
    support = ROOT / 'tests/reference/client/controller/capture.py'
    spec = importlib.util.spec_from_file_location('slime_contact_bounded_comparison', support)
    capture = importlib.util.module_from_spec(spec); spec.loader.exec_module(capture)
    inputs = [executable, support, HERE / 'finite.json', HERE / 'provenance.json', *[HERE / name for name in P.SOURCES], HERE / 'compare.py']
    def fingerprint(path):
        if path != executable: return P.digest(path)
        # Instrumented products can exceed the bounded JSON member size.
        # Stream every product byte both before and after execution.
        with path.open('rb') as stream: return hashlib.file_digest(stream, 'sha256').hexdigest()
    before = {str(path): fingerprint(path) for path in inputs}
    report = {'schema': 'SLIME_CONTACT_COMPARISON_V1', 'status': 'FAIL', 'input_before_sha256': before, 'negative_controls': negative}
    try:
        work = output / 'native-work'; work.mkdir()
        receipt = capture.capture([str(executable), 'slime-contact-reference', str(work).encode('utf-8').hex()], output, 'native', 120, os.environ.copy(), work)
        report['native'] = receipt; capture.require_success(receipt, empty_stderr=True)
        observed = rows((output / receipt['stdout_file']).read_text(encoding='utf-8'))
        compare(reference, observed)
        report.update(status='PASS', calls=len(observed), selected_state_scalars=sum(P.scalars(projection(row[name])) for row in reference['rows'] for name in ('before', 'after')),
                      returns=24, source_exception_prefixes=6, adapter_failure_prefixes=2,
                      scope='Prepared direct UW contact observations. Exact common scalar/entity/Random/sound/statistic values and six source exception/caller prefixes; two authored observer failures compare their completed state and UW caller interruption, without equating Java exception to native adapter status. Original-only Math Random, World counts, size, unsent/dirty statistic maps are retained but excluded from the native projection. No tick, frame or sustained gameplay qualification.')
    finally:
        report['input_after_sha256'] = {str(path): fingerprint(path) for path in inputs}
        unchanged = before == report['input_after_sha256']
        if not unchanged: report['status'] = 'FAIL'
        (output / 'comparison.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8', newline='\n')
        P.require(unchanged, 'comparison inputs stay unchanged')
    print('Slime original/native:', report['calls'], 'calls;', negative, 'negative controls; report=' + str(output / 'comparison.json'))


if __name__ == '__main__': main()
