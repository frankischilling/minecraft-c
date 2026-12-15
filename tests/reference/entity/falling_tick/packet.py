"""Strict archive-free admission of the executed-original Falling Sand corpus."""
import hashlib
import json
from pathlib import Path
import re

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
JAR = 'af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c'
PROFILE_COUNT, CALL_COUNT = 23, 30
SOURCES = ('FallingTickObservation.java', 'FallingTickJdi.java', 'profiles.tsv', 'class-names.txt',
           '../mob_tick/ConstructorJson.java', 'capture_reference.py')
STATE_KEYS = {'actor', 'falling', 'actor_random', 'world_random', 'math_random', 'cells', 'planes',
              'items', 'world_entities', 'scheduled', 'membership', 'remote', 'editing', 'events'}


def need(value, message):
    if not value:
        raise ValueError(message)


def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def load(path):
    def unique(pairs):
        result = {}
        for key, value in pairs:
            need(key not in result, 'Duplicate JSON key')
            result[key] = value
        return result
    return json.loads(Path(path).read_text(encoding='utf-8'), object_pairs_hook=unique)


def equal(a, b):
    if type(a) is not type(b):
        return False
    if isinstance(a, dict):
        return set(a) == set(b) and all(equal(a[k], b[k]) for k in a)
    if isinstance(a, list):
        return len(a) == len(b) and all(equal(x, y) for x, y in zip(a, b))
    return a == b


def integer(value, bits=32):
    need(type(value) is int and -(1 << (bits - 1)) <= value < (1 << (bits - 1)), 'Signed integral source word')


def word(value, length):
    need(type(value) is str and re.fullmatch('[0-9a-f]{' + str(length) + '}', value), 'Raw floating/Random word')


def random(value):
    need(type(value) is list and len(value) == 3, 'Complete Random state')
    word(value[0], 16); word(value[2], 16)
    need(int(value[0], 16) < 1 << 48 and type(value[1]) is bool, 'Random LCG/cache domains')


def primitive(value, name, pins):
    fields = {f['name']: f['descriptor'] for f in pins['classes'][name]['fields']
              if not f['access'] & 8 and f['descriptor'] in ('Z', 'I', 'F', 'D') and f['name'] != 'aD'}
    need(type(value) is dict and set(value) == set(fields), 'Complete actual primitive ' + name + ' fields')
    for key, kind in fields.items():
        v = value[key]
        if kind == 'Z': need(type(v) is bool, 'Boolean source field')
        elif kind == 'I': integer(v)
        else: word(v, 8 if kind == 'F' else 16)


def entity(value, pins):
    need(type(value) is dict and set(value) == {'base', 'bounds', 'world'}, 'Entity projection')
    primitive(value['base'], 'sn', pins)
    need(type(value['bounds']) is list and len(value['bounds']) == 6, 'Complete source bounds')
    for v in value['bounds']: word(v, 16)
    need(value['world'] in ('PRIMARY', 'FOREIGN', None), 'Actual World role')


def state(value, pins):
    need(type(value) is dict and set(value) == STATE_KEYS, 'Complete state projection')
    entity(value['actor'], pins); primitive(value['falling'], 'ju', pins)
    for key in ('actor_random', 'world_random', 'math_random'): random(value[key])
    need(type(value['cells']) is list and len(value['cells']) == 36, 'Complete selected cell grid')
    coordinates = [(x, y, z) for x in range(7, 10) for z in range(7, 10) for y in range(6, 10)]
    for row, xyz in zip(value['cells'], coordinates):
        need(type(row) is list and len(row) == 5 and tuple(row[:3]) == xyz, 'Ordered selected cells')
        for v in row: integer(v)
        need(0 <= row[3] <= 255 and 0 <= row[4] <= 15, 'Cell domains')
    need(type(value['planes']) is list and len(value['planes']) == 5, 'Five complete Chunk plane hashes')
    for v in value['planes']: word(v, 16)
    need(type(value['items']) is list and len(value['items']) <= 8, 'Bounded actual Item publications')
    for item in value['items']:
        need(type(item) is dict and set(item) == {'entity', 'item', 'stack', 'world_member', 'chunk_members'}, 'Actual Item state')
        entity(item['entity'], pins); primitive(item['item'], 'hl', pins)
        need(type(item['stack']) is list and len(item['stack']) == 4, 'Complete Stack fields')
        for v in item['stack']: integer(v)
        need(type(item['world_member']) is bool, 'World membership Boolean')
        integer(item['chunk_members']); need(item['chunk_members'] >= 0, 'Chunk occurrence count')
    for key in ('world_entities', 'membership'):
        integer(value[key]); need(value[key] >= 0, 'Collection size')
    need(type(value['scheduled']) is list and len(value['scheduled']) <= 16, 'Scheduled inventory')
    for row in value['scheduled']:
        need(type(row) is list and len(row) == 5, 'Complete scheduled source fields')
        for v in row[:4]: integer(v)
        integer(row[4], 64)
    need(type(value['remote']) is type(value['editing']) is bool, 'World flags')
    need(type(value['events']) is list and len(value['events']) < 1024, 'Bounded ordered WorldAccess events')
    for event in value['events']:
        need(type(event) is list and event and event[0] in ('cell', 'range', 'add', 'sound'), 'Observed callback kind')
        if event[0] in ('cell', 'range'):
            need(len(event) == (7 if event[0] == 'cell' else 10), 'Complete callback operands/prefix')
            for v in event[1:-2]: integer(v)
            need(type(event[-2]) is bool, 'Observed actor death prefix'); integer(event[-1])
        elif event[0] == 'add':
            need(len(event) == 7 and type(event[2]) is type(event[5]) is bool, 'Actual publication prefix')
            for i in (1, 3, 4, 6): integer(event[i])
        else:
            need(len(event) == 7 and type(event[1]) is str, 'Sound callback')
            for v in event[2:5]: word(v, 16)
            for v in event[5:]: word(v, 8)


def profiles():
    values = [[int(v) for v in line.split(' ')] for line in (HERE / 'profiles.tsv').read_text().splitlines()]
    need(len(values) == PROFILE_COUNT and all(len(p) == 10 and p[0] == i for i, p in enumerate(values)), 'Finite profile inventory')
    return values


def rows(values, pins, native=False):
    order = [(p[0], step) for p in profiles() for step in range(p[9])]
    need(type(values) is list and len(values) == len(order) == CALL_COUNT, 'Complete finite call sequence')
    previous = None
    for row, (case, step) in zip(values, order):
        keys = {'case', 'step', 'returned', 'exception', 'before', 'after', 'item_random_unpaired'}
        keys.add('pc' if native else 'exception_frames')
        need(type(row) is dict and set(row) == keys, 'Complete source/native row')
        integer(row['case']); integer(row['step'])
        need((row['case'], row['step']) == (case, step) and type(row['returned']) is bool, 'Ordered call identity/result')
        need(row['exception'] in ('NONE', 'java/lang/IllegalStateException', 'java/lang/NullPointerException') and
             row['returned'] == (row['exception'] == 'NONE'), 'Actual Throwable/return')
        if native: integer(row['pc']); need(row['pc'] >= 0, 'Actual native caller site')
        else: need(type(row['exception_frames']) is list and all(type(v) is str for v in row['exception_frames']), 'Original Throwable frames')
        state(row['before'], pins); state(row['after'], pins)
        need(type(row['item_random_unpaired']) is list and len(row['item_random_unpaired']) == len(row['after']['items']), 'Raw unpaired constructor entropy census')
        for v in row['item_random_unpaired']: random(v)
        if step:
            need(equal(previous, row['before']), 'Uninterrupted multi-tick history')
        previous = row['after']
    return values


def common(row):
    return {k: v for k, v in row.items() if k not in ('exception_frames', 'item_random_unpaired', 'pc')}


def entropy(values):
    # HL's full constructor executes four Math.random() calls; each original
    # nextDouble consumes two LCG transitions. Item private Random construction
    # has separate clock entropy and performs no selected paired draw.
    items = 0
    for row in values:
        before, after = row['before'], row['after']
        need(equal(before['actor_random'], after['actor_random']) and
             equal(before['world_random'], after['world_random']), 'Unchanged qualified actor/World Random streams')
        count = len(after['items']) - len(before['items'])
        need(0 <= count <= 1, 'Actual constructor/publication census')
        seed = int(before['math_random'][0], 16)
        for _ in range(count * 8): seed = (seed * 0x5deece66d + 11) & ((1 << 48) - 1)
        need(after['math_random'][0] == f'{seed:016x}' and
             equal(before['math_random'][1:], after['math_random'][1:]), 'Independent shared-Math draw/cache audit')
        items += count
    return {'items': items, 'math_next_double': items * 4, 'math_lcg_steps': items * 8}


def trace(value, raw):
    need(type(value) is dict and set(value) == {'event', 'call', 'events'} and value['event'] == 'call', 'Passive call journal')
    integer(value['call']); need(type(value['events']) is list and 0 < len(value['events']) < 16384, 'Passive event extent')
    def location(site):
        need(type(site) is dict and set(site) == {'class', 'method', 'descriptor', 'pc'} and
             all(type(site[k]) is str and site[k] for k in ('class', 'method', 'descriptor')), 'Actual source location')
        integer(site['pc'], 64); need(site['pc'] >= 0, 'Actual source bytecode index')
    for event in value['events']:
        need(type(event) is dict and event.get('kind') in ('ENTRY', 'RETURN', 'STORE', 'EXCEPTION'), 'Passive event kind')
        kind = event['kind']
        need(set(event) == ({'kind', 'site'} if kind in ('ENTRY', 'RETURN') else
             {'kind', 'site', 'field', 'value'} if kind == 'STORE' else {'kind', 'class', 'site', 'frames'}), 'Complete passive event')
        location(event['site'])
        if kind == 'STORE':
            need(event['field'] in ('ju.b', 'sn.be'), 'Selected actual source field')
            if event['field'] == 'ju.b': integer(event['value'])
            else: need(type(event['value']) is bool, 'Actual death-field store')
        if kind == 'EXCEPTION':
            need(type(event['class']) is str and type(event['frames']) is list and 0 < len(event['frames']) <= 128, 'Actual Throwable stack')
            for frame in event['frames']: location(frame)
    entries = [v for v in value['events'] if v['kind'] == 'ENTRY' and v['site']['class'] == 'ju' and v['site']['method'] == 'w_']
    need(len(entries) == 1 and entries[0]['site'] == {'class': 'ju', 'method': 'w_', 'descriptor': '()V', 'pc': 0}, 'Actual JU entry')
    exceptions = [v for v in value['events'] if v['kind'] == 'EXCEPTION']
    if raw['returned']:
        need(not exceptions and any(v['kind'] == 'RETURN' and v['site']['class'] == 'ju' and v['site']['method'] == 'w_' for v in value['events']), 'Normal original JU return')
        return 0
    need(len(exceptions) == 1 and exceptions[0]['class'] == raw['exception'], 'Actual original interruption')
    names = []
    for frame in exceptions[0]['frames']:
        if frame['class'] == 'FallingTickObservation' and frame['method'] == 'main': break
        names.append(frame['class'] + '.' + frame['method'])
    need(equal(names, raw['exception_frames']), 'Actual Throwable frames agree with independent ordinary transport')
    frames = [f for f in exceptions[0]['frames'] if f['class'] == 'ju' and f['method'] == 'w_' and f['descriptor'] == '()V']
    need(len(frames) == 1, 'Unique actual JU caller frame')
    integer(frames[0]['pc']); need(0 <= frames[0]['pc'] < 321, 'JU Code extent'); return frames[0]['pc']


def codes(values, pins):
    need(type(values) is list and values, 'Actual loaded Code observations')
    seen = set()
    for value in values:
        need(type(value) is dict and set(value) == {'event', 'class', 'method', 'descriptor', 'bytes', 'sha256'} and value['event'] == 'code', 'Complete Code record')
        key = value['class'], value['method'], value['descriptor']; need(key not in seen, 'Unique Code identity'); seen.add(key)
        expected = [m for m in pins['classes'][key[0]]['methods'] if m['name'] == key[1] and m['descriptor'] == key[2]]
        need(len(expected) == 1 and type(value['bytes']) is int and value['bytes'] == expected[0]['code_length'] and value['sha256'] == expected[0]['code_sha256'], 'Loaded Code equals supplied archive')
    need(('ju', 'w_', '()V') in seen and ('sn', 'b', '(DDD)V') in seen and ('hl', '<init>', '(Lfd;DDDLiz;)V') in seen, 'Reached tick/mover/drop constructors')


def receipt(value, data_path=None):
    need(type(value) is dict and set(value) == {'schema', 'status', 'profiles', 'calls_per_vm', 'roles',
         'ordinary', 'debugger', 'input_before_sha256', 'input_after_sha256', 'helper_before_sha256',
         'helper_after_sha256', 'finite_sha256', 'source_pins_sha256'} and
         value['schema'] == 'FALLING_TICK_CAPTURE_RECEIPT_V1' and value['status'] == 'PASS', 'Capture receipt')
    need(type(value['profiles']) is int and value['profiles'] == PROFILE_COUNT and type(value['calls_per_vm']) is int and value['calls_per_vm'] == CALL_COUNT and
         value['roles'] == ['ordinary-interpreter', 'ordinary-default', 'JDI-interpreter', 'JDI-default'], 'Four fresh target roles')
    for key in ('input', 'helper'):
        before, after = value[key + '_before_sha256'], value[key + '_after_sha256']
        need(type(before) is dict and before and equal(before, after), 'Immutable captured inputs/helpers')
        for name, pin in before.items(): need(type(name) is str and name, 'Input identity'); word(pin, 64)
    for key in ('ordinary', 'debugger'):
        need(type(value[key]) is list and len(value[key]) == 2, 'Complete independent process receipts')
        for run in value[key]:
            need(type(run) is dict and set(run) == {'exit', 'timed_out', 'output_overflow', 'pipe_capture_complete', 'reader_errors', 'stdout_sha256', 'stderr_sha256'} and
                 type(run['exit']) is int and run['exit'] == 0 and run['timed_out'] is False and run['output_overflow'] is False and
                 run['pipe_capture_complete'] is True and run['reader_errors'] == {}, 'Bounded successful original process')
            word(run['stdout_sha256'], 64); word(run['stderr_sha256'], 64)
    word(value['finite_sha256'], 64); word(value['source_pins_sha256'], 64)
    if data_path is not None:
        need(value['finite_sha256'] == digest(data_path) and value['source_pins_sha256'] == digest(HERE / 'source-pins.json'), 'Qualified raw packet bytes')


def finite(value=None, pins=None):
    from_disk = value is None
    value = load(HERE / 'finite.json') if from_disk else value
    pins = load(HERE / 'source-pins.json') if pins is None else pins
    need(type(value) is dict and set(value) == {'schema', 'producer_sha256', 'source_pins_sha256', 'raw_runs', 'traces', 'codes'} and value['schema'] == 'FALLING_TICK_FINITE_V1', 'Finite packet schema')
    need(value['producer_sha256'] == {name: digest(HERE / name) for name in SOURCES}, 'Producer source admission')
    need(value['source_pins_sha256'] == digest(HERE / 'source-pins.json') and pins['archive']['sha256'] == JAR, 'Original source pins')
    if from_disk: receipt(load(HERE / 'capture-receipt.json'), HERE / 'finite.json')
    need(type(value['raw_runs']) is list and len(value['raw_runs']) == 4 and type(value['traces']) is list and len(value['traces']) == 2 and type(value['codes']) is list and len(value['codes']) == 2, 'Four separate target VMs')
    for run in value['raw_runs']: rows(run, pins); entropy(run)
    for run in value['raw_runs'][1:]:
        need(equal([common(r) for r in run], [common(r) for r in value['raw_runs'][0]]), 'Independent VM selected state equality')
    pcs = []
    for journals, observed, raw in zip(value['traces'], value['codes'], value['raw_runs'][2:]):
        codes(observed, pins); need(type(journals) is list and len(journals) == CALL_COUNT, 'Complete passive journal')
        current = []
        for i, (journal, row) in enumerate(zip(journals, raw)):
            need(type(journal['call']) is int and journal['call'] == i, 'Actual passive call identity')
            current.append(trace(journal, row))
        pcs.append(current)
    need(equal(pcs[0], pcs[1]), 'Interpreter/default original caller PCs')
    expected = [dict(common(row), pc=pc) for row, pc in zip(value['raw_runs'][0], pcs[0])]
    return value, pins, expected


def compare(expected, actual, pins):
    rows(actual, pins, native=True)
    entropy(actual)
    for i, (left, right) in enumerate(zip(expected, actual)):
        selected = dict(common(right), pc=right['pc'])
        need(equal(left, selected), f'Original/native call {i} differs')
