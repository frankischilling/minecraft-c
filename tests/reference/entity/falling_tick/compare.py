"""Compare ordinary native Falling Sand ticks with the executed-original packet."""
import argparse
import copy
import importlib.util
import json
import os
from pathlib import Path
import re
import sys
import tempfile

sys.dont_write_bytecode = True
import packet as P


def module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    value = importlib.util.module_from_spec(spec); spec.loader.exec_module(value)
    return value


def controls(data, pins, expected):
    rejected = 0
    def refusal(call):
        nonlocal rejected
        try: call()
        except (ValueError, KeyError, TypeError): rejected += 1
        else: raise ValueError('Corrupt Falling Sand evidence admitted')
    actual = [dict(P.common(row), pc=want['pc'], item_random_unpaired=copy.deepcopy(row['item_random_unpaired']))
              for row, want in zip(data['raw_runs'][0], expected)]
    P.compare(expected, actual, pins)
    mutations = [lambda v: v.pop(), lambda v: v.reverse(), lambda v: v[0].update(case=False),
        lambda v: v[0].update(step=False), lambda v: v[0].update(returned=1), lambda v: v[0].update(pc=False),
        lambda v: v[0].update(extra=0), lambda v: v[0].update(exception='NATIVE'),
        lambda v: v[1]['after']['actor']['base'].pop('aQ'),
        lambda v: v[1]['after']['actor']['base'].update(aQ='0000000000000000'),
        lambda v: v[1]['after']['actor']['bounds'].__setitem__(1, '0000000000000000'),
        lambda v: v[1]['after']['falling'].update(b=0), lambda v: v[1]['after']['falling'].update(b=True),
        lambda v: v[1]['after']['actor_random'].__setitem__(0, '0000000000000000'),
        lambda v: v[1]['after']['world_random'].__setitem__(1, 0),
        lambda v: v[1]['after']['planes'].__setitem__(0, '0000000000000000')]
    placed = next(i for i, r in enumerate(actual) if r['case'] == 7)
    drop = next(i for i, r in enumerate(actual) if r['case'] == 8)
    timeout = next(i for i, r in enumerate(actual) if r['case'] == 16)
    landing = next(i for i, r in enumerate(actual) if r['case'] == 17)
    mutations += [lambda v: v[placed]['after']['scheduled'][0].__setitem__(4, 4),
        lambda v: v[placed]['after']['cells'][18].__setitem__(3, 13),
        lambda v: v[drop]['after']['math_random'].__setitem__(0, '0000000000000000'),
        lambda v: v[drop]['after']['items'][0]['stack'].__setitem__(1, 2),
        lambda v: v[drop]['after']['items'][0]['item'].update(c=0),
        lambda v: v[drop]['after']['items'][0]['entity']['base'].update(aP='0000000000000000'),
        lambda v: v[drop]['after']['items'][0]['entity']['base'].update(bF=False),
        lambda v: v[drop]['after']['items'][0].update(world_member=False),
        lambda v: v[drop]['after']['items'][0].update(chunk_members=0),
        lambda v: v[timeout]['after']['actor']['base'].update(be=True),
        lambda v: v[landing]['after']['actor']['base'].update(be=False),
        lambda v: v[timeout].update(pc=280), lambda v: v[landing].update(pc=312),
        lambda v: v[timeout]['after']['events'][0].__setitem__(-2, True),
        lambda v: v[drop]['after']['events'].clear(),
        lambda v: v[drop]['item_random_unpaired'][0].__setitem__(0, '0001000000000000')]
    for mutate in mutations:
        bad = copy.deepcopy(actual); mutate(bad); refusal(lambda: P.compare(expected, bad, pins))
    for mutate in (lambda v: v['producer_sha256'].clear(), lambda v: v['raw_runs'].pop(),
                   lambda v: v['raw_runs'][1][0]['after']['actor']['base'].update(be=False),
                   lambda v: v['traces'][0].pop(), lambda v: v['codes'][0][0].update(bytes=True),
                   lambda v: v['codes'][0][0].update(sha256='0' * 64)):
        bad = copy.deepcopy(data); mutate(bad); refusal(lambda: P.finite(bad, pins))
    bad = copy.deepcopy(data)
    for run in bad['raw_runs']: run[drop]['after']['math_random'][0] = '0000000000000000'
    refusal(lambda: P.finite(bad, pins))
    r = P.load(P.HERE / 'capture-receipt.json')
    for mutate in (lambda v: v.update(status='FAIL'), lambda v: v.update(calls_per_vm=True),
                   lambda v: v['ordinary'][0].update(exit=True), lambda v: v['debugger'][0].update(output_overflow=True),
                   lambda v: v['helper_after_sha256'].clear(), lambda v: v['input_after_sha256'].clear()):
        bad = copy.deepcopy(r); mutate(bad); refusal(lambda: P.receipt(bad))
    trace = copy.deepcopy(data['traces'][0][timeout])
    event = next(v for v in trace['events'] if v['kind'] == 'EXCEPTION')
    frame = next(f for f in event['frames'] if f['class'] == 'ju')
    frame['descriptor'] = '()I'
    refusal(lambda: P.trace(trace, data['raw_runs'][2][timeout]))
    return rejected


def run(args, data, pins, expected, negatives):
    executable = args.executable.resolve(strict=True)
    args.work_dir.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix='falling-tick-reference-', dir=args.work_dir.resolve()))
    resources = module('falling_declared_resources', P.ROOT / 'tests/tools/entity/test_mob_construction.py')
    for name, value in resources.RESOURCES.items():
        path = output / 'resources' / name; path.parent.mkdir(parents=True, exist_ok=True); path.write_bytes(value)
    worlds = output / 'worlds'; worlds.mkdir()
    capture = module('falling_native_capture', P.ROOT / 'tests/reference/client/controller/capture.py')
    paths = [executable, Path(__file__).resolve(), P.HERE / 'packet.py', P.HERE / 'finite.json', P.HERE / 'capture-receipt.json',
             P.HERE / 'source-pins.json', *[P.HERE / name for name in P.SOURCES], P.ROOT / 'tests/entity/falling_sand/reference.c',
             P.ROOT / 'tests/world/runtime/test_world_random_tick.c', P.ROOT / 'tests/tools/entity/test_mob_construction.py',
             P.ROOT / 'tests/reference/client/controller/capture.py']
    paths += [p for folder in ('src', 'include') for p in (P.ROOT / folder).rglob('*') if p.suffix in ('.c', '.h', '.inc')]
    paths += [p for p in (output / 'resources').rglob('*') if p.is_file()]
    before = {str(p.resolve()): P.digest(p) for p in paths}
    report = {'schema': 'FALLING_TICK_COMPARISON_V1', 'status': 'FAIL', 'input_before_sha256': before,
              'scope': '23 finite profiles/30 actual JU ticks. Exact primitive fields/bounds, seeded actor/World/shared-Math streams, '
                       'five complete Chunk plane hashes, scheduled records, callbacks, Item fields and actual memberships. '
                       'Original Throwable class and caller PC pair. New Item private clock entropy and global Entity IDs remain unpaired. '
                       'No graphical, whole-World-tick or unrestricted collision/hook claim.', 'negative_controls': negatives}
    try:
        receipt = capture.capture([str(executable), str(output / 'resources'), str(worlds), str(P.HERE / 'profiles.tsv')],
                                  output, 'native', 150, os.environ.copy(), output)
        report['native'] = receipt; capture.require_success(receipt, empty_stderr=True)
        text = (output / receipt['stdout_file']).read_text()
        P.need(re.fullmatch(r'Falling Sand original replay: 23 profiles; [1-9][0-9]* native checks', text.splitlines()[-1]), 'Complete ordinary native entry')
        actual = [json.loads(s.partition(' ')[2]) for s in text.splitlines() if s.startswith('FALLING_TICK_NATIVE ')]
        P.compare(expected, actual, pins)
        report.update(status='PASS', calls=P.CALL_COUNT, profiles=P.PROFILE_COUNT,
                      independent_entropy_audit=P.entropy(actual),
                      failure_pcs=[{'case': r['case'], 'step': r['step'], 'class': r['exception'], 'pc': r['pc']} for r in actual if not r['returned']])
    finally:
        report['input_after_sha256'] = {str(p.resolve()): P.digest(p) for p in paths}
        unchanged = P.equal(before, report['input_after_sha256'])
        if not unchanged: report['status'] = 'FAIL'
        (output / 'comparison.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8', newline='\n')
        P.need(unchanged, 'Source/product/packet/resources stayed unchanged')
    print(f'Original/native Falling Sand: 30 calls; {negatives} negative controls; report={output / "comparison.json"}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--executable', type=Path); parser.add_argument('--work-dir', type=Path)
    parser.add_argument('--self-test', action='store_true'); args = parser.parse_args()
    data, pins, expected = P.finite(); negatives = controls(data, pins, expected)
    if args.self_test:
        print(f'Falling Sand packet: 30 original calls; {negatives} negative controls; no native process'); return
    P.need(args.executable and args.work_dir, 'Native executable/work-dir required'); run(args, data, pins, expected, negatives)


if __name__ == '__main__':
    main()
