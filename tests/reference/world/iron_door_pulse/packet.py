"""Typed admission of the finite original Iron Door scheduled pulse."""

import copy
import hashlib
import importlib.util
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
DOOR = ROOT / 'tests/reference/item/door_placement'
SPEC = importlib.util.spec_from_file_location('pulse_common_types', DOOR / 'observation.py')
O = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(O)
need, exact, loads, integer, word = O.need, O.exact, O.loads, O.integer, O.word
OPERATIONS = (
    'press',
    'repeat',
    'drain0',
    'time19',
    'drain19',
    'time20',
    'drain20',
    'drain20_again',
)
SCOPE = 'Eight prepared original single-player controller/Button/Iron Door calls in four fresh VMs; ordinary loaded presence, scheduled deadline and force=false drain; authored World clock progression; no direct release, tick-loop, GUI or audio qualification.'
ORIGINAL = tuple(
    'tests/reference/world/iron_door_pulse/' + n
    for n in ('PulseObservation.java', 'PulseJdi.java', 'profiles.tsv', 'capture_reference.py')
) + (
    'tests/reference/item/door_placement/DoorObservation.java',
    'tests/reference/item/door_placement/capture_reference.py',
    'tests/reference/item/door_placement/source-pins.json',
    'tests/reference/client/controller/capture.py',
    'tests/reference/entity/player/classfile.py',
    'tests/reference/entity/player/ConstructorJson.java',
)
PROCESSING = tuple(
    'tests/reference/world/iron_door_pulse/' + n
    for n in ('packet.py', 'export_reference.py', 'compare.py')
) + (
    'tests/reference/item/door_placement/observation.py',
    'tests/reference/client/player_statistics/support.py',
)


def digest(path):
    path = Path(path)
    need(path.stat().st_size <= 16 * 1024 * 1024, 'bounded evidence input')
    return hashlib.sha256(path.read_bytes()).hexdigest()


def load(path):
    digest(path)
    return loads(Path(path).read_text(encoding='utf-8'))


def captured_source(capture, relative, expected):
    values = [
        v
        for p, v in capture['input_before_sha256'].items()
        if p.replace(chr(92), '/').endswith('/' + relative)
    ]
    need(len(values) == 1 and values[0] == expected, 'actually executed source ' + relative)


def receipt(value):
    need(
        value['schema'] == 'IRON_DOOR_PULSE_CAPTURE_V1'
        and value['status'] == 'PASS_ORIGINAL_IRON_DOOR_PULSE'
        and type(value['profiles']) is int
        and value['profiles'] == 1
        and type(value['calls_per_vm']) is int
        and value['calls_per_vm'] == 8
        and value['vm_modes']
        == ['ordinary-interpreter', 'JDI-interpreter', 'ordinary-default', 'JDI-default']
        and exact(value['input_before_sha256'], value['input_after_sha256'])
        and exact(value['helper_before_sha256'], value['helper_after_sha256']),
        'complete immutable four-VM pulse receipt',
    )
    for kind in ('ordinary', 'debugger'):
        need(
            type(value[kind]) is list and len(value[kind]) == 2,
            'independent ordinary/passive roles',
        )
        for process in value[kind]:
            need(
                type(process['exit']) is int
                and process['exit'] == 0
                and process['timed_out'] is False
                and process['pipe_capture_complete'] is True
                and process['reader_errors'] == {}
                and process['output_overflow'] is False,
                'complete bounded original process',
            )


def event(value):
    need(type(value) is list and value and type(value[0]) is str, 'typed actual callback')
    need(
        len(value) >= 4 and all(integer(v) and 0 <= v <= 15 for v in value[-3:]),
        'actual partial metadata tail',
    )
    if value[0] in ('cell', 'range'):
        need(
            len(value) == (7 if value[0] == 'cell' else 10)
            and all(integer(v) for v in value[1:-3]),
            'actual point/range callback',
        )
    elif value[0] == 'sound':
        need(
            len(value) == 10
            and type(value[1]) is str
            and all(word(v, 16) for v in value[2:5])
            and all(word(v, 8) for v in value[5:7]),
            'complete actual sound words',
        )
    elif value[0] == 'level':
        need(
            len(value) == 10
            and value[1] in ('same', 'null', 'other')
            and all(integer(v) for v in value[2:7]),
            'actual effect and Player identity',
        )
    else:
        raise ValueError('unexpected callback requires separate qualification')


def state(value):
    need(
        type(value) is dict
        and set(value)
        == {
            'time',
            'loaded',
            'cells',
            'scheduled',
            'membership',
            'world_random',
            'player_random',
            'item_random',
            'editing',
            'remote',
            'selected_empty',
            'events',
        },
        'closed selected pulse state',
    )
    need(
        type(value['time']) is int
        and -(1 << 63) <= value['time'] < 1 << 63
        and integer(value['membership'])
        and 0 <= value['membership'] < 128,
        'actual clock/membership',
    )
    for name in ('loaded', 'editing', 'remote', 'selected_empty'):
        need(type(value[name]) is bool, 'actual Boolean ' + name)
    coordinates = [[8, 63, 8], [8, 64, 8], [8, 65, 8], [9, 64, 8], [10, 64, 8]]
    need(type(value['cells']) is list and len(value['cells']) == 5, 'five actual circuit cells')
    for cell, xyz in zip(value['cells'], coordinates):
        need(
            type(cell) is list
            and len(cell) == 5
            and all(integer(v) for v in cell)
            and exact(cell[:3], xyz)
            and 0 <= cell[3] <= 255
            and 0 <= cell[4] <= 15,
            'actual selected cell',
        )
    need(
        type(value['scheduled']) is list and len(value['scheduled']) < 128,
        'bounded actual scheduled list',
    )
    for item in value['scheduled']:
        need(
            type(item) is list
            and len(item) == 5
            and all(integer(v) for v in item[:4])
            and type(item[4]) is int
            and -(1 << 63) <= item[4] < 1 << 63,
            'actual scheduled coordinates/ID/deadline',
        )
    need(value['membership'] == len(value['scheduled']), 'paired scheduled structures')
    for name in ('world_random', 'player_random', 'item_random'):
        O.stream(value[name])
    need(
        type(value['events']) is list and len(value['events']) < 128, 'bounded cumulative callbacks'
    )
    for item in value['events']:
        event(item)


def raw_rows(rows):
    need(type(rows) is list and len(rows) == 8, 'all eight original calls')
    for i, row in enumerate(rows):
        need(
            type(row) is dict
            and set(row)
            == {
                'schema',
                'step',
                'operation',
                'returned',
                'result',
                'exception',
                'exception_message',
                'exception_frames',
                'before',
                'after',
            }
            and row['schema'] == 'IRON_DOOR_PULSE_RAW_V1'
            and type(row['step']) is int
            and row['step'] == i
            and row['operation'] == OPERATIONS[i]
            and row['returned'] is True
            and row['exception'] == 'NONE'
            and row['exception_message'] is None
            and exact(row['exception_frames'], []),
            'actual typed original identity/return',
        )
        need(
            row['result'] is None if i in (3, 5) else type(row['result']) is bool,
            'actual Boolean or void result',
        )
        state(row['before'])
        state(row['after'])
        if i:
            need(
                exact(rows[i - 1]['after'], row['before']),
                'actual uninterrupted sequence continuity',
            )
    return rows


def key(site):
    return tuple(site[n] for n in ('class', 'method', 'descriptor'))


def trace(value, row):
    need(
        type(value) is dict
        and set(value) == {'event', 'call', 'events'}
        and value['event'] == 'call'
        and type(value['call']) is int
        and value['call'] == row['step']
        and type(value['events']) is list
        and 0 < len(value['events']) < 4096,
        'complete passive call inventory',
    )
    events = []
    stack = []
    for i, item in enumerate(value['events']):
        need(
            type(item) is dict
            and set(item) == {'sequence', 'value'}
            and type(item['sequence']) is int
            and item['sequence'] == i,
            'actual ordered passive event',
        )
        e = item['value']
        need(
            type(e) is dict and e.get('kind') in ('ENTRY', 'RETURN'),
            'only actual normally completed source methods',
        )
        O.site(e['site'])
        need(
            set(e)
            == (
                {'kind', 'site', 'receiver', 'arguments'}
                if e['kind'] == 'ENTRY'
                else {'kind', 'site', 'result'}
            ),
            'closed passive event',
        )
        if e['kind'] == 'ENTRY':
            need(type(e['arguments']) is list, 'actual source arguments')
            stack.append(e)
        else:
            need(stack and key(stack[-1]['site']) == key(e['site']), 'actual nested source return')
            entry = stack.pop()
            if key(e['site']) == ('fd', 'a', '(IIIIII)Z'):
                need(
                    exact(entry['arguments'], [2, 56, 0, 18, 72, 16]) and e['result'] is True,
                    'ordinary original loaded range accepted',
                )
        events.append(e)
    need(not stack, 'every selected source entry returned')
    step = row['step']
    root = (
        ('ob', 'a', '(Lgs;Lfd;Liz;IIII)Z')
        if step < 2
        else ('fd', 'a', '(J)V')
        if step in (3, 5)
        else ('fd', 'a', '(Z)Z')
    )
    need(
        key(events[0]['site']) == root
        and events[0]['kind'] == 'ENTRY'
        and key(events[-1]['site']) == root
        and events[-1]['kind'] == 'RETURN'
        and exact(events[-1]['result'], row['result']),
        'actual selected ordinary entry/return',
    )
    args = events[0]['arguments']
    if step < 2:
        need(
            len(args) == 7
            and args[0]['player'] is True
            and args[1]['world'] is True
            and args[2] is None
            and exact(args[3:], [10, 64, 8, 5]),
            'actual empty-hand controller target',
        )
    elif step in (3, 5):
        need(
            exact(args, [{'J': '0000000000000013' if step == 3 else '0000000000000014'}]),
            'actual authored original clock delegate',
        )
    else:
        need(exact(args, [False]), 'ordinary force=false scheduled drain')
    entries = [e for e in events if e['kind'] == 'ENTRY']
    schedule = [e for e in entries if key(e['site']) == ('fd', 'c', '(IIIII)V')]
    need(
        len(schedule) == (1 if step == 0 else 0)
        and (not schedule or exact(schedule[0]['arguments'], [10, 64, 8, 77, 20])),
        'one actual twenty-tick schedule, no repeat extension',
    )
    release = [e for e in entries if key(e['site']) == ('oi', 'a', '(Lfd;IIILjava/util/Random;)V')]
    need(
        len(release) == (1 if step == 6 else 0)
        and (not release or exact(release[0]['arguments'][1:4], [10, 64, 8])),
        'one actual due-drain release, no forced release',
    )
    effects = [e for e in entries if key(e['site']) == ('fd', 'a', '(Lgs;IIIII)V')]
    need(
        len(effects) == (1 if step in (0, 6) else 0)
        and all(exact(e['arguments'], [None, 1003, 8, 64, 8, 0]) for e in effects),
        'actual Door effect with source NULL Player',
    )
    return events


def code_records(codes, pins):
    seen = set()
    for code in codes:
        need(
            type(code) is dict
            and set(code) == {'event', 'class', 'method', 'descriptor', 'bytes', 'sha256'}
            and code['event'] == 'code',
            'closed live Code pin',
        )
        k = code['class'], code['method'], code['descriptor']
        need(k not in seen and k[0] in pins['classes'], 'unique original Code owner')
        seen.add(k)
        method = next(
            (m for m in pins['classes'][k[0]]['methods'] if (m['name'], m['descriptor']) == k[1:]),
            None,
        )
        need(
            method is not None
            and type(code['bytes']) is int
            and code['bytes'] == method['code_length']
            and code['sha256'] == method['code_sha256'],
            'executing original Code bytes',
        )
    required = {
        ('ob', 'a', '(Lgs;Lfd;Liz;IIII)Z'),
        ('oi', 'a', '(Lfd;IIILgs;)Z'),
        ('oi', 'a', '(Lfd;IIILjava/util/Random;)V'),
        ('oi', 'd', '(Lfd;IIII)Z'),
        ('le', 'b', '(Lfd;IIII)V'),
        ('le', 'a', '(Lfd;IIIZ)V'),
        ('fd', 's', '(III)Z'),
        ('fd', 'r', '(III)Z'),
        ('fd', 'c', '(IIIII)V'),
        ('fd', 'a', '(Z)Z'),
        ('fd', 'a', '(IIIIII)Z'),
        ('ok', 'a', '(II)Z'),
        ('qy', 'a', '(J)Lqy;'),
        ('fd', 'a', '(J)V'),
        ('ei', 'a', '(J)V'),
    }
    need(required <= seen, 'all exercised circuit/scheduler methods have actual live pins')


def projected(rows, traces):
    raw_rows(rows)
    need(type(traces) is list and len(traces) == 8, 'eight passive call receipts')
    for row, observed in zip(rows, traces):
        trace(observed, row)
    return [
        {
            **{
                k: copy.deepcopy(row[k])
                for k in ('step', 'operation', 'returned', 'result', 'exception', 'before', 'after')
            },
            'pc': None,
        }
        for row in rows
    ]


def read():
    proof = load(HERE / 'provenance.json')
    need(
        type(proof) is dict
        and set(proof)
        == {
            'schema',
            'scope',
            'archive_sha256',
            'original_sources',
            'processing_sources',
            'generated_sources',
            'capture_sha256',
            'finite_sha256',
            'raw_output_sha256',
        }
        and proof['schema'] == 'IRON_DOOR_PULSE_PROVENANCE_V1'
        and proof['scope'] == SCOPE
        and proof['archive_sha256'] == O.JAR,
        'closed pulse provenance',
    )
    for field, names in (('original_sources', ORIGINAL), ('processing_sources', PROCESSING)):
        need(
            type(proof[field]) is dict and set(proof[field]) == set(names),
            'closed executed/processing source inventory',
        )
        for name, pin in proof[field].items():
            need(digest(ROOT / name) == pin, 'actual bound source ' + name)
    need(
        type(proof['generated_sources']) is dict
        and set(proof['generated_sources']) == {'class-names.txt', 'source-pins.json'},
        'closed generated source inventory',
    )
    for name, pin in proof['generated_sources'].items():
        need(digest(HERE / name) == pin, 'actual generated source ' + name)
    need(
        digest(HERE / 'capture-receipt.json') == proof['capture_sha256']
        and digest(HERE / 'finite.json') == proof['finite_sha256'],
        'actual capture and finite hashes',
    )
    capture = load(HERE / 'capture-receipt.json')
    receipt(capture)
    for name, pin in proof['original_sources'].items():
        captured_source(capture, name, pin)
    for name, pin in proof['generated_sources'].items():
        matches = [
            v
            for p, v in capture['input_before_sha256'].items()
            if '/.local/' in p.replace(chr(92), '/')
            and p.replace(chr(92), '/').endswith('/' + name)
        ]
        need(len(matches) == 1 and matches[0] == pin, 'actually generated and executed input')
    need(O.JAR in capture['input_before_sha256'].values(), 'original archive actually executed')
    extra = load(HERE / 'source-pins.json')
    pins = load(DOOR / 'source-pins.json')
    need(
        extra['archive'] == pins['archive']
        and extra['shared_classes_sha256'] == digest(DOOR / 'source-pins.json')
        and not (extra['classes'].keys() & pins['classes'].keys()),
        'one canonical shared class inventory plus new owners',
    )
    pins['classes'].update(extra['classes'])
    finite = load(HERE / 'finite.json')
    need(
        type(finite) is dict
        and set(finite) == {'schema', 'scope', 'rows', 'raw_runs', 'traces', 'code_runs'}
        and finite['schema'] == 'IRON_DOOR_PULSE_FINITE_V1'
        and finite['scope'] == SCOPE
        and type(finite['raw_runs']) is list
        and len(finite['raw_runs']) == 4
        and type(finite['traces']) is list
        and len(finite['traces']) == 2
        and type(finite['code_runs']) is list
        and len(finite['code_runs']) == 2,
        'complete finite four-VM inventory',
    )
    for i in range(2):
        code_records(finite['code_runs'][i], pins)
        for rows in finite['raw_runs'][i * 2 : i * 2 + 2]:
            need(
                exact(projected(rows, finite['traces'][i]), finite['rows']),
                'four original projections agree exactly',
            )
    return finite


def compare(expected, actual):
    need(
        type(actual) is list and len(actual) == len(expected) == 8,
        'all eight native sequence calls',
    )
    for left, right in zip(expected, actual):
        need(
            type(right) is dict
            and set(right)
            == {'step', 'operation', 'returned', 'result', 'exception', 'pc', 'before', 'after'}
            and type(right['step']) is int
            and type(right['returned']) is bool
            and type(right['pc']) is int
            and 0 <= right['pc'] <= 251,
            'typed native source receipt',
        )
        target = copy.deepcopy(left)
        target['pc'] = right['pc']
        difference = O.difference(target, right)
        need(
            difference is None, 'Iron Door pulse step ' + str(left['step']) + ' ' + str(difference)
        )
