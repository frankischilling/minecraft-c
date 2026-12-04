"""Typed unchanged-original Door observations and selected native projection."""
import copy
import json
from pathlib import Path
import re

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
JAR = 'af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c'
SCOPES = (
    '59 prepared unchanged-original HU placement and IZ wrapper calls in four fresh VMs; actual World/Chunk/Player/Stack and callback prefixes; no controller, tick, GUI or natural gameplay qualification.',
    '25 prepared unchanged-original LE activation and left-click calls in four fresh VMs; actual metadata/range/effect order, Player identity and recursive upper descent; no controller, tick, audio or GUI qualification.')
UNPAIRED = {'plane_sha256', 'statistics_raw', 'light_queue', 'world_entities', 'world_players', 'chunk_modified'}
PLANES = {'blocks', 'metadata', 'skylight', 'block_light', 'heightmap'}


def need(value, message):
    if not value: raise ValueError(message)


def pairs(items):
    result = {}
    for key, value in items:
        need(key not in result, 'duplicate JSON key')
        result[key] = value
    return result


def loads(text):
    return json.loads(text, object_pairs_hook=pairs, parse_constant=lambda word: (_ for _ in ()).throw(ValueError('nonfinite JSON')))


def exact(a, b):
    if type(a) is not type(b): return False
    if isinstance(a, dict): return a.keys() == b.keys() and all(exact(a[k], b[k]) for k in a)
    if isinstance(a, list): return len(a) == len(b) and all(exact(x, y) for x, y in zip(a, b))
    return a == b


def integer(v): return type(v) is int and -(1 << 31) <= v < 1 << 31

def word(v, n): return type(v) is str and re.fullmatch('[0-9a-f]{' + str(n) + '}', v) is not None


def profiles(directory=HERE, activation=False):
    rows = [[int(v) for v in line.split(' ')] for line in (Path(directory) / 'profiles.tsv').read_text(encoding='ascii').splitlines()]
    need(len(rows) == (23 if activation else 58) and all(len(p) == 12 and p[0] == i and all(integer(v) for v in p) for i, p in enumerate(rows)), 'closed Door profiles')
    need(all(p[1] in (0, 1) and p[2] in (0, 1) for p in rows), 'entry and material')
    return rows


def stream(value):
    need(type(value) is list and len(value) == 3 and word(value[0], 16) and int(value[0], 16) < 1 << 48 and type(value[1]) is bool and word(value[2], 16), 'complete Random seed and Gaussian cache')


def event(value, activation=False):
    need(type(value) is list and value and type(value[0]) is str, 'actual callback event')
    if value[0] in ('cell', 'range'):
        n = 10 if value[0] == 'cell' else 13
        need(len(value) == n and all(integer(v) for v in value[1:-2]) and type(value[-2]) is bool and integer(value[-1]), 'typed partial-mutation callback')
    elif value[0] == 'level':
        need(activation and len(value) == 7 and value[1] in ('same', 'null', 'other') and all(integer(v) for v in value[2:]), 'actual effect and Player identity')
    else:
        raise ValueError('unexpected callback requires separate qualification: ' + value[0])


def state(value, profile, activation=False):
    common = {'cells', 'planes', 'editing', 'remote', 'stack', 'inventory_same', 'slot_same', 'world_random', 'player_random', 'item_random', 'statistics', 'events'}
    need(type(value) is dict and set(value) == common | UNPAIRED, 'closed original Door state')
    cells = value['cells']; expected = []
    for x in range(7, 10):
        for z in range(7, 10):
            ys = range(63, 77 if x == z == 8 else 66) if activation else range(profile[5], profile[5] + 3)
            expected.extend([x, y, z] for y in ys)
    need(type(cells) is list and len(cells) == len(expected), 'observed cell inventory')
    for row, coordinates in zip(cells, expected):
        need(type(row) is list and len(row) == 5 and all(integer(v) for v in row) and exact(row[:3], coordinates) and 0 <= row[3] <= 255 and 0 <= row[4] <= 15, 'actual coordinate and nibble')
    for name, digits in (('planes', 16), ('plane_sha256', 64)):
        need(type(value[name]) is dict and set(value[name]) == PLANES and all(word(v, digits) for v in value[name].values()), 'complete actual plane digest')
    for name in ('editing', 'remote', 'inventory_same', 'slot_same', 'chunk_modified'): need(type(value[name]) is bool, 'actual Boolean ' + name)
    need(type(value['stack']) is dict and set(value['stack']) == {'id', 'count', 'animation', 'damage'} and all(integer(v) for v in value['stack'].values()), 'actual retained Stack')
    for name in ('world_random', 'player_random', 'item_random'): stream(value[name])
    need(type(value['statistics']) is dict and set(value['statistics']) == {'used_wood', 'used_iron'} and all(integer(v) for v in value['statistics'].values()), 'actual selected statistics')
    raw = value['statistics_raw']; need(type(raw) is dict and set(raw) == {'total', 'unsent', 'dirty'} and type(raw['dirty']) is bool, 'actual full statistics')
    for name in ('total', 'unsent'):
        rows = raw[name]; need(type(rows) is list and all(type(r) is list and len(r) == 2 and all(integer(v) for v in r) for r in rows) and all(rows[i][0] < rows[i+1][0] for i in range(len(rows)-1)), 'ordered statistic IDs')
    need(type(value['events']) is list and len(value['events']) < 128, 'bounded callback sequence')
    for item in value['events']: event(item, activation)
    need(type(value['light_queue']) is list and len(value['light_queue']) < 128, 'bounded observed lighting list')
    for region in value['light_queue']: need(type(region) is list and len(region) == 7 and region[0] in ('sky', 'block') and all(integer(v) for v in region[1:]), 'actual lighting region')
    need(integer(value['world_entities']) and integer(value['world_players']), 'actual World list counts')


def raw_rows(rows, directory=HERE, activation=False):
    expected = [(p[0], step, p) for p in profiles(directory, activation) for step in range(p[10 if activation else 11])]
    need(type(rows) is list and len(rows) == len(expected) == (25 if activation else 59), 'complete original call inventory')
    for call, (row, (case, step, profile)) in enumerate(zip(rows, expected)):
        need(type(row) is dict and set(row) == {'schema', 'call', 'case', 'step', 'input', 'returned', 'result', 'exception', 'exception_message', 'exception_frames', 'before', 'after'} and row['schema'] == ('DOOR_ACT_RAW_V1' if activation else 'DOOR_RAW_V1') and type(row['call']) is int and row['call'] == call and type(row['case']) is int and row['case'] == case and type(row['step']) is int and row['step'] == step and exact(row['input'], profile), 'typed original identity')
        need(type(row['returned']) is bool and row['exception'] in ('NONE', 'java/lang/NullPointerException', 'java/lang/IllegalStateException') and row['returned'] == (row['exception'] == 'NONE'), 'actual source outcome')
        need(row['exception_message'] is None or type(row['exception_message']) is str, 'actual exception text')
        need(type(row['exception_frames']) is list and len(row['exception_frames']) < 32 and all(type(v) is str and re.fullmatch('[A-Za-z0-9_.$]+', v) for v in row['exception_frames']) and (not row['exception_frames']) == row['returned'], 'actual source stack')
        need((row['result'] is None if not row['returned'] or activation and profile[1] == 1 else type(row['result']) is bool), 'source Boolean or void return')
        state(row['before'], profile, activation); state(row['after'], profile, activation)
    return rows


def site(value):
    need(type(value) is dict and set(value) == {'class', 'method', 'descriptor', 'pc'} and all(type(value[k]) is str for k in ('class', 'method', 'descriptor')) and type(value['pc']) is int and value['pc'] >= 0, 'typed actual source site')


def code_records(codes, pins, activation=False):
    seen = set()
    for code in codes:
        need(type(code) is dict and set(code) == {'event', 'class', 'method', 'descriptor', 'bytes', 'sha256'} and code['event'] == 'code', 'closed executing Code pin')
        key = code['class'], code['method'], code['descriptor']; need(key not in seen and key[0] in pins['classes'], 'unique original Code owner'); seen.add(key)
        method = next((m for m in pins['classes'][key[0]]['methods'] if (m['name'], m['descriptor']) == key[1:]), None)
        need(method is not None and type(code['bytes']) is int and code['bytes'] == method['code_length'] and code['sha256'] == method['code_sha256'], 'actual executing original bytecode')
    required = {('le', 'a', '(Lfd;IIILgs;)Z'), ('le', 'b', '(Lfd;IIILgs;)V'), ('fd', 'd', '(IIII)V'), ('fd', 'a', '(Lgs;IIIII)V')} if activation else {('hu', 'a', '(Liz;Lgs;Lfd;IIII)Z'), ('iz', 'a', '(Lgs;Lfd;IIII)Z'), ('le', 'a', '(Lfd;III)Z'), ('le', 'b', '(Lfd;IIII)V'), ('fd', 'b', '(IIIII)Z'), ('fd', 'i', '(IIII)V'), ('dc', 'a', '(Lvr;I)V')}
    need(required <= seen, 'all exercised Door methods have live Code pins')


def trace(value, row, activation=False):
    need(type(value) is dict and set(value) == {'event', 'call', 'events'} and value['event'] == 'call' and type(value['call']) is int and value['call'] == row['call'] and type(value['events']) is list and len(value['events']) < 4096, 'complete passive call')
    for sequence, item in enumerate(value['events']):
        need(type(item) is dict and set(item) == {'sequence', 'value'} and type(item['sequence']) is int and item['sequence'] == sequence, 'actual source event order')
        event = item['value']; need(type(event) is dict and event.get('kind') in ('ENTRY', 'RETURN', 'STORE', 'EXCEPTION'), 'actual method/store event')
        site(event.get('site'))
        names = {'ENTRY': {'kind', 'site', 'receiver', 'arguments'}, 'RETURN': {'kind', 'site', 'result'}, 'STORE': {'kind', 'site', 'receiver', 'field', 'before', 'value'}, 'EXCEPTION': {'kind', 'site', 'class', 'frames', 'catch'}}
        need(set(event) == names[event['kind']], 'closed source event')
        if event['kind'] == 'STORE':
            need(event['field'] in ('fd.o', 'iz.a'), 'selected original field')
            t = bool if event['field'] == 'fd.o' else int
            need(type(event['before']) is t and type(event['value']) is t, 'typed actual field store')
        if event['kind'] == 'EXCEPTION':
            need(type(event['frames']) is list and len(event['frames']) < 64 and event['class'] == row['exception'], 'actual exception frames')
            for frame in event['frames']: site(frame)
            if event['catch'] is not None: site(event['catch'])
    events = [e['value'] for e in value['events']]
    entry = ('le', 'b' if row['input'][1] else 'a', '(Lfd;IIILgs;)V' if row['input'][1] else '(Lfd;IIILgs;)Z') if activation else (('iz', 'a', '(Lgs;Lfd;IIII)Z') if row['input'][1] else ('hu', 'a', '(Liz;Lgs;Lfd;IIII)Z'))
    roots = [e for e in events if e['kind'] == 'ENTRY' and tuple(e['site'][k] for k in ('class', 'method', 'descriptor')) == entry]
    need(bool(roots), 'actual selected entry was invoked')
    exceptions = [e for e in events if e['kind'] == 'EXCEPTION']
    need(len(exceptions) == (0 if row['returned'] else 1), 'actual return versus interrupted source')
    if not activation and row['result'] is True:
        stores = [e for e in events if e['kind'] == 'STORE' and e['field'] == 'fd.o']
        need([e['value'] for e in stores] == [True, False], 'actual editing-field store order')
        sets = [e for e in events if e['kind'] == 'ENTRY' and (e['site']['class'], e['site']['method'], e['site']['descriptor']) == ('fd', 'b', '(IIIII)Z')]
        need(len(sets) == 2 and sets[0]['arguments'][1] == row['input'][5] + 1 and sets[1]['arguments'][1] == row['input'][5] + 2, 'actual lower then upper setter order')
        decrements = [e for e in events if e['kind'] == 'STORE' and e['field'] == 'iz.a']
        need(len(decrements) == 1 and decrements[0]['before'] == row['before']['stack']['count'] and decrements[0]['value'] == row['after']['stack']['count'], 'actual final Stack store')
    if activation and row['case'] in (17, 18):
        descend = [e for e in events if e['kind'] == 'ENTRY' and (e['site']['class'], e['site']['method'], e['site']['descriptor']) == ('le', 'a', '(Lfd;IIILgs;)Z')]
        need(len(descend) == 11 and [e['arguments'][2] for e in descend] == list(range(74, 63, -1)), 'actual ten-upper recursive descent')
    return events


def project(row, observed, activation=False):
    events = trace(observed, row, activation)
    result = {k: copy.deepcopy(row[k]) for k in ('case', 'step', 'returned', 'result', 'exception')}
    result['pc'] = None
    if not row['returned']:
        failure = next(e for e in events if e['kind'] == 'EXCEPTION')
        if activation: key = ('le', 'b' if row['input'][1] else 'a', '(Lfd;IIILgs;)V' if row['input'][1] else '(Lfd;IIILgs;)Z')
        else: key = ('iz', 'a', '(Lgs;Lfd;IIII)Z') if row['input'][1] else ('hu', 'a', '(Liz;Lgs;Lfd;IIII)Z')
        frames = [f for f in failure['frames'] if tuple(f[k] for k in ('class', 'method', 'descriptor')) == key]
        need(bool(frames), 'actual interrupted entry frame'); result['pc'] = frames[-1]['pc']
    for name in ('before', 'after'): result[name] = {k: copy.deepcopy(v) for k, v in row[name].items() if k not in UNPAIRED}
    return result


def difference(a, b, path=''):
    if type(a) is not type(b): return path + ': type'
    if isinstance(a, dict):
        if a.keys() != b.keys(): return path + ': keys'
        for k in a:
            d = difference(a[k], b[k], path + '/' + k)
            if d: return d
    elif isinstance(a, list):
        if len(a) != len(b): return path + ': length'
        for i, (x, y) in enumerate(zip(a, b)):
            d = difference(x, y, path + '/' + str(i))
            if d: return d
    elif a != b: return path + ': ' + repr(a) + ' != ' + repr(b)
    return None


def compare(expected, actual, activation=False):
    need(type(actual) is list and len(actual) == len(expected) == (25 if activation else 59), 'complete native Door inventory')
    for left, right in zip(expected, actual):
        need(type(right) is dict and set(right) == {'case', 'step', 'returned', 'result', 'exception', 'pc', 'before', 'after'} and type(right['case']) is int and type(right['step']) is int and type(right['returned']) is bool and type(right['pc']) is int and 0 <= right['pc'] <= (138 if activation else 476), 'typed native source receipt')
        target = copy.deepcopy(left)
        if target['pc'] is None: target['pc'] = right['pc']
        d = difference(target, right); need(d is None, 'Door case ' + str(left['case']) + ' step ' + str(left['step']) + ' ' + str(d))
