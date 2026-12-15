"""Typed original Bow observations and their declared native projection."""
import copy
import importlib.util
import json
from pathlib import Path
import re
import sys

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
spec = importlib.util.spec_from_file_location('bow_arrow_arithmetic', ROOT / 'tests/reference/entity/arrow_construction/observation.py')
A = importlib.util.module_from_spec(spec); spec.loader.exec_module(A)
JAR = 'af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c'
SCOPE = '28 prepared unchanged-original QZ Bow and IX ammo calls in four fresh VMs; actual constructor entropy remains unpaired; no controller, tick, GUI, natural gameplay or performance claim.'
need, exact, loads = A.need, A.exact, A.loads


def integer(value): return type(value) is int and -(1 << 31) <= value < 1 << 31
def word(value, n): return type(value) is str and re.fullmatch('[0-9a-f]{' + str(n) + '}', value) is not None


def profiles(directory=HERE):
    value = [[int(v) for v in line.split(' ')] for line in (Path(directory) / 'profiles.tsv').read_text(encoding='ascii').splitlines()]
    need(len(value) == 27 and all(len(row) == 13 and all(integer(v) for v in row) and row[0] == i and row[1] in (0, 1) and
         row[2] in (0, 1) and 0 <= row[3] <= 5 and row[4] in (*range(36), -1, -2) and row[6] in (*range(36), -1) and
         row[9] in range(9) and row[10] in (0, 1) and row[11] == (2 if i == 21 else 1) and row[12] in (0, 1)
         for i, row in enumerate(value)), 'closed Bow profiles')
    return value


def stack(value):
    need(value is None or type(value) is dict and set(value) == {'id', 'count', 'animation', 'damage'} and
         all(integer(v) for v in value.values()), 'actual stack scalars')


def slots(value, maximum):
    need(type(value) is list and len(value) <= maximum, 'bounded inventory slots')
    previous = -1
    for item in value:
        need(type(item) is dict and set(item) == {'slot', 'value', 'bow', 'one', 'two'} and type(item['slot']) is int and
             previous < item['slot'] < maximum and all(type(item[k]) is bool for k in ('bow', 'one', 'two')) and item['value'] is not None,
             'ordered live slot and aliases')
        previous = item['slot']; stack(item['value'])


def publication(value):
    need(type(value) is dict and set(value) == {'arrow', 'world_contains', 'chunk_contains', 'chunk_flag', 'chunk_coordinate', 'world_entities'} and
         all(type(value[k]) is bool for k in ('world_contains', 'chunk_contains', 'chunk_flag')) and integer(value['world_entities']) and
         type(value['chunk_coordinate']) is list and len(value['chunk_coordinate']) == 3 and all(integer(v) for v in value['chunk_coordinate']),
         'actual publication parent')
    A.snapshot(value['arrow']); need(value['arrow']['class'] == 'sl', 'actual Arrow class')


def state(value):
    need(type(value) is dict and set(value) == {'counter', 'main', 'armor', 'selected', 'dirty', 'bow', 'ammo_one', 'ammo_two', 'inventory_same',
         'item_random', 'world_random', 'math_random', 'player', 'world_entities', 'world_players', 'remote', 'sounds', 'publications', 'current'}, 'closed raw state')
    slots(value['main'], 36); slots(value['armor'], 4)
    for key in ('counter', 'selected', 'world_entities', 'world_players'): need(integer(value[key]), 'actual int ' + key)
    for key in ('dirty', 'inventory_same', 'remote'): need(type(value[key]) is bool, 'actual bool ' + key)
    for key in ('bow', 'ammo_one', 'ammo_two'): stack(value[key])
    for key in ('item_random', 'world_random', 'math_random'): A.stream(value[key])
    A.snapshot(value['player']); need(value['player']['class'] == 'dc', 'genuine concrete Player')
    A.snapshot(value['current'])
    need(type(value['sounds']) is list and len(value['sounds']) <= 2, 'bounded actual sounds')
    for sound in value['sounds']:
        need(type(sound) is dict and set(sound) == {'name', 'position', 'volume', 'pitch'} and sound['name'] == 'random.bow', 'actual Bow sound')
        A.vector(sound['position'], 3, 16); need(word(sound['volume'], 8) and word(sound['pitch'], 8), 'actual sound binary32')
    need(type(value['publications']) is list and len(value['publications']) <= 2, 'bounded actual publications')
    for item in value['publications']: publication(item)


def raw_rows(rows, directory=HERE):
    expected = [(p[0], step, p) for p in profiles(directory) for step in range(p[11])]
    need(type(rows) is list and len(rows) == len(expected) == 28, 'complete original calls')
    for call, (row, (case, step, profile)) in enumerate(zip(rows, expected)):
        need(type(row) is dict and set(row) == {'schema', 'call', 'case', 'step', 'input', 'returned', 'result', 'exception', 'exception_message',
             'exception_frames', 'before', 'after'} and row['schema'] == 'BOW_RAW_V1' and type(row['call']) is int and row['call'] == call and
             type(row['case']) is int and row['case'] == case and type(row['step']) is int and row['step'] == step and exact(row['input'], profile), 'original call identity')
        need(type(row['returned']) is bool and row['exception'] in ('NONE', 'java/lang/NullPointerException', 'java/lang/IllegalStateException') and
             row['returned'] == (row['exception'] == 'NONE') and (row['exception_message'] is None or type(row['exception_message']) is str), 'original outcome')
        need(type(row['exception_frames']) is list and len(row['exception_frames']) <= 8 and
             all(type(v) is str and re.fullmatch('[A-Za-z0-9_$.]+', v) for v in row['exception_frames']) and
             (not row['exception_frames']) == row['returned'], 'actual source exception frames')
        if not row['returned']: need(row['result'] is None, 'interrupted call has no return')
        elif profile[1] == 1: need(type(row['result']) is bool, 'IX actual Boolean result')
        else:
            result = row['result']; need(type(result) is dict and set(result) == {'same_input', 'value'} and type(result['same_input']) is bool, 'QZ actual return identity')
            stack(result['value'])
        state(row['before']); state(row['after'])
    return rows


def arrow_projection(value):
    value = copy.deepcopy(value)
    for key in ('id', 'motion', 'angles', 'random'): value.pop(key)
    return value


def state_projection(value):
    result = copy.deepcopy(value)
    for key in ('counter', 'math_random', 'current'): result.pop(key)
    result['player_random'] = result.pop('player')['random']
    for item in result['publications']: item['arrow'] = arrow_projection(item['arrow'])
    return result


def source_pc(row, trace):
    if row['returned']: return None
    exceptions = [e for e in trace['events'] if e['kind'] == 'EXCEPTION']
    need(len(exceptions) == 1 and exceptions[0]['class'] == row['exception'], 'actual single source exception')
    qz = [f for f in exceptions[0]['frames'] if f['class'] == 'qz' and f['method'] == 'a' and f['descriptor'] == '(Liz;Lfd;Lgs;)Liz;']
    need(len(qz) == 1, 'actual QZ caller on exception stack')
    return qz[0]['pc']


def site(value):
    need(type(value) is dict and set(value) == {'class', 'method', 'descriptor', 'pc'} and
         type(value['pc']) is int and value['pc'] >= 0 and all(type(value[k]) is str for k in ('class', 'method', 'descriptor')),
         'typed actual source location')


def project(row, trace):
    return {key: copy.deepcopy(row[key]) for key in ('case', 'step', 'returned', 'result', 'exception')} | {
        'pc': source_pc(row, trace), 'before': state_projection(row['before']), 'after': state_projection(row['after'])}


def compact_trace(value):
    need(value.get('event') == 'call', 'actual call journal')
    selected = []
    for item in value['events']:
        event = item['value']
        if event['kind'] == 'EXCEPTION' or event['kind'] in ('ENTRY', 'RETURN') and event['site']['class'] in ('qz', 'ix', 'fd', 'sl', 'java.util.Random'):
            selected.append(copy.deepcopy(event))
    return {'call': value['case'], 'entry_arrow': value['entry_arrow'], 'exception_arrow': value['exception_arrow'],
            'return_arrow': value['return_arrow'], 'events': selected}


def code_records(codes, pins):
    seen = set()
    for code in codes:
        need(type(code) is dict and set(code) == {'event', 'class', 'method', 'descriptor', 'bytes', 'sha256'} and code['event'] == 'code', 'closed live Code record')
        key = code['class'], code['method'], code['descriptor']; need(key not in seen and key[0] in pins['classes'], 'unique actual Code binding'); seen.add(key)
        method = next((m for m in pins['classes'][key[0]]['methods'] if (m['name'], m['descriptor']) == key[1:]), None)
        need(method is not None and type(code['bytes']) is int and code['bytes'] == method['code_length'] and code['sha256'] == method['code_sha256'], 'actually executed original Code')
    need({('qz', 'a', '(Liz;Lfd;Lgs;)Liz;'), ('ix', 'c', '(I)Z'), ('ix', 'f', '(I)I'), ('sl', '<init>', '(Lfd;Lls;)V'),
          ('sl', 'a', '(DDDFF)V'), ('fd', 'b', '(Lsn;)Z'), ('fd', 'a', '(Lsn;Ljava/lang/String;FF)V')} <= seen, 'all reached Bow dependencies pinned')


def trace(value, row):
    need(type(value) is dict and set(value) == {'call', 'entry_arrow', 'exception_arrow', 'return_arrow', 'events'} and
         type(value['call']) is int and value['call'] == row['call'] and type(value['events']) is list and len(value['events']) < 512, 'compact passive call identity')
    for key in ('entry_arrow', 'exception_arrow', 'return_arrow'): A.snapshot(value[key])
    events = value['events']; pending = []; draws = []; heading = []
    for event in events:
        need(type(event) is dict and event.get('kind') in ('ENTRY', 'RETURN', 'EXCEPTION'), 'typed source event')
        site(event.get('site')); location = event['site']
        if event['kind'] == 'EXCEPTION':
            need(set(event) == {'kind', 'frames', 'site', 'class', 'message', 'catch'} and type(event['frames']) is list and len(event['frames']) <= 32,
                 'actual exception frame receipt')
            for frame in event['frames']: site(frame)
            if event['catch'] is not None: site(event['catch'])
            continue
        need(set(event) == ({'kind', 'site', 'receiver', 'arguments', 'random'} if event['kind'] == 'ENTRY' else {'kind', 'site', 'result', 'random'}), 'closed selected method observation')
        if location['class'] == 'sl' and location['method'] == 'a' and location['descriptor'] == '(DDDFF)V' and event['kind'] == 'ENTRY': heading.append(event)
        if location['class'] != 'java.util.Random' or location['method'] != 'nextGaussian': continue
        A.stream(event['random'])
        if event['kind'] == 'ENTRY': pending.append(event['random'])
        else:
            need(bool(pending) and type(event['result']) is dict and set(event['result']) == {'D'} and word(event['result']['D'], 16), 'actual Gaussian return')
            before = pending.pop(); A.gaussian_transition(before, event['random'], event['result']['D'])
            if draws: need(exact(draws[-1][1], before), 'one actual Arrow Gaussian stream')
            draws.append((before, event['random'], event['result']['D']))
    need(not pending, 'complete Gaussian calls')
    arrow = value['return_arrow']
    if arrow is not None:
        need(len(draws) == 3 and len(heading) == 1 and exact(arrow['random'], draws[-1][1]), 'actual three constructor Gaussian draws')
        args = heading[0]['arguments']; need(len(args) == 5, 'actual heading operands')
        A.heading_arithmetic([a['D'] for a in args[:3]], args[3]['F'], args[4]['F'], [d[2] for d in draws], arrow)
        need(row['after']['counter'] == row['before']['counter'] + 1, 'actual new Entity allocation counter')
        if row['after']['current'] is not None: need(exact(arrow, row['after']['current']), 'published actual constructor receiver')
    else: need(not draws and not heading and row['after']['counter'] == row['before']['counter'], 'no Arrow construction before gate or failure')
    returns = [e for e in events if e['kind'] == 'RETURN' and (e['site']['class'], e['site']['method'], e['site']['descriptor']) == ('fd', 'b', '(Lsn;)Z')]
    if row['case'] == 20: need(len(returns) == 1 and returns[0]['result'] is False, 'actual rejected World insertion ignored by QZ')
    if row['exception'] == 'NONE': need(not any(e['kind'] == 'EXCEPTION' for e in events), 'normal original return')
    else: need(source_pc(row, value) in (1, 10, 35, 55), 'actual interrupted Bow caller site')
    return len(draws)


def compare(expected, actual):
    need(type(actual) is list and len(actual) == len(expected) == 28, 'native complete call inventory')
    for left, right in zip(expected, actual):
        need(type(right) is dict and set(right) == {'case', 'step', 'returned', 'result', 'exception', 'pc', 'before', 'after'} and
             type(right['case']) is int and type(right['step']) is int and type(right['returned']) is bool and type(right['pc']) is int and
             0 <= right['pc'] <= 60, 'closed native call identity')
        target = copy.deepcopy(left)
        if target['pc'] is None: target['pc'] = right['pc']
        need(exact(target, right), 'exact native Bow state, return, exception or interrupted caller differs at case ' + str(left['case']) + ' step ' + str(left['step']))
