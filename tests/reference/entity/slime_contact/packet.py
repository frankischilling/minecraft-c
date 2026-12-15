"""Strict finite original Slime contact observations; no Java dependency to read."""
import hashlib
import json
from pathlib import Path
import re

HERE = Path(__file__).resolve().parent
JAR = 'af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c'
SCHEMA = 'SLIME_CONTACT_V1'
SCOPE = '32 prepared unchanged-original CPU component calls in each of two fresh VMs; no ticks, frames or natural gameplay qualification.'
LIBRARIES = {
    'org/lwjgl/lwjgl/lwjgl/2.9.0/lwjgl-2.9.0.jar': 'c5fb453896fb511a7f949090795c79773f6d6c92e4d13d1f3100f4b2e331471a',
    'org/lwjgl/lwjgl/lwjgl_util/2.9.0/lwjgl_util-2.9.0.jar': '474c2ca620f4147c72db9fa582993688d3c9bca5aed9d9e937ec4fa89b3c2fad',
    'net/java/jinput/jinput/2.0.5/jinput-2.0.5.jar': '79b5a4f5829e1a49a415711f7fb8eb5b9ad22defa72929fda2da96ec30d3f018',
    'net/java/jutils/jutils/1.0.0/jutils-1.0.0.jar': 'c3334ff39cf0ab3b54925619101054c90098b7c733b1e7834c7b75e4c41e84a5',
}
SOURCES = ('SlimeContactObservation.java', 'capture_reference.py', 'packet.py', 'profiles.tsv', 'source-pins.json')


def require(ok, message):
    if not ok: raise ValueError(message)


def digest(path):
    path = Path(path)
    require(path.stat().st_size <= 8 * 1024 * 1024, 'bounded packet member')
    return hashlib.sha256(path.read_bytes()).hexdigest()


def pairs(items):
    value = {}
    for key, item in items:
        require(key not in value, 'duplicate JSON key')
        value[key] = item
    return value


def loads(text):
    return json.loads(text, object_pairs_hook=pairs,
                      parse_constant=lambda word: (_ for _ in ()).throw(ValueError('nonfinite JSON number')))


def load(path):
    path = Path(path)
    require(path.stat().st_size <= 8 * 1024 * 1024, 'bounded JSON member')
    return loads(path.read_text(encoding='utf-8'))


def exact(a, b):
    if type(a) is not type(b): return False
    if isinstance(a, dict): return a.keys() == b.keys() and all(exact(a[k], b[k]) for k in a)
    if isinstance(a, list): return len(a) == len(b) and all(exact(x, y) for x, y in zip(a, b))
    return a == b


def scalars(value):
    if isinstance(value, dict): return sum(scalars(v) for v in value.values())
    if isinstance(value, list): return sum(scalars(v) for v in value)
    return 1


def profiles():
    rows = [line.split(' ') for line in (HERE / 'profiles.tsv').read_text(encoding='ascii').splitlines()]
    require(len(rows) == 31 and all(len(row) == 6 and row[0] == str(i) and row[5] == ('2' if i == 23 else '1')
                                  for i, row in enumerate(rows)), 'profile transport')
    return rows


def word(value, n): return type(value) is str and re.fullmatch('[0-9a-f]{' + str(n) + '}', value) is not None
def integer(value): return type(value) is int and -(1 << 31) <= value < 1 << 31


def random(value):
    require(value is None or type(value) is list and len(value) == 3 and word(value[0], 16) and
            int(value[0], 16) < 1 << 48 and type(value[1]) is bool and word(value[2], 16), 'Random seed and cache')


def entity(value):
    require(type(value) is dict and set(value) == {'position', 'motion', 'bounds', 'world_same', 'removed', 'attacked', 'random'}, 'Entity fields')
    for name, count in (('position', 3), ('motion', 3), ('bounds', 6)):
        require(type(value[name]) is list and len(value[name]) == count and all(word(v, 16) for v in value[name]), 'Entity binary64 ' + name)
    require(all(type(value[k]) is bool for k in ('world_same', 'removed', 'attacked')), 'Entity flags')
    random(value['random'])


def state(value):
    require(type(value) is dict and set(value) == {'slime', 'size', 'player', 'health', 'previous_health', 'hurt_resistance', 'hurt_time',
            'hurt_maximum', 'previous_damage', 'idle', 'armor_remainder', 'damage_animation', 'damage_yaw', 'limb', 'world_random',
            'math_random', 'world_counts', 'remote', 'difficulty', 'statistics', 'sounds'}, 'state fields')
    entity(value['slime']); entity(value['player'])
    for name in ('size', 'health', 'previous_health', 'hurt_resistance', 'hurt_time', 'hurt_maximum', 'previous_damage', 'idle', 'armor_remainder', 'difficulty'):
        require(integer(value[name]), 'int ' + name)
    for name in ('damage_animation', 'damage_yaw', 'limb'): require(word(value[name], 8), 'binary32 ' + name)
    random(value['world_random']); random(value['math_random'])
    require(type(value['world_counts']) is list and len(value['world_counts']) == 2 and all(integer(v) for v in value['world_counts']), 'world counts')
    require(type(value['remote']) is bool, 'World remote')
    stats = value['statistics']
    require(type(stats) is dict and set(stats) == {'total', 'unsent', 'dirty'} and type(stats['dirty']) is bool, 'statistics fields')
    for name in ('total', 'unsent'):
        rows = stats[name]
        require(type(rows) is list and all(type(row) is list and len(row) == 2 and all(integer(v) for v in row) for row in rows) and
                all(rows[i][0] < rows[i+1][0] for i in range(len(rows)-1)), 'ordered statistics')
    require(type(value['sounds']) is list and len(value['sounds']) <= 2, 'sounds')
    for sound in value['sounds']:
        require(type(sound) is dict and set(sound) == {'name', 'position', 'volume', 'pitch'} and sound['name'] in ('random.hurt', 'mob.slimeattack') and
                type(sound['position']) is list and len(sound['position']) == 3 and all(word(v, 16) for v in sound['position']) and
                word(sound['volume'], 8) and word(sound['pitch'], 8), 'original sound')


def validate_rows(rows):
    expected = [(i, step, profile) for i, profile in enumerate(profiles()) for step in range(int(profile[5]))]
    require(type(rows) is list and len(rows) == len(expected) == 32, 'original call count')
    for row, (index, step, profile) in zip(rows, expected):
        require(type(row) is dict and set(row) == {'schema', 'case', 'step', 'input', 'result', 'exception', 'exception_frames', 'before', 'after'} and
                row['schema'] == 'SLIME_CONTACT_ROW_V1' and type(row['case']) is int and row['case'] == index and
                type(row['step']) is int and row['step'] == step and exact(row['input'], profile) and row['result'] is None, 'row identity')
        require(row['exception'] in ('NONE', 'java/lang/NullPointerException', 'java/lang/IllegalStateException') and
                type(row['exception_frames']) is list and len(row['exception_frames']) <= 8 and
                all(type(v) is str and re.fullmatch('[A-Za-z0-9_$.]+', v) for v in row['exception_frames']) and
                (not row['exception_frames']) == (row['exception'] == 'NONE'), 'original exception stack')
        state(row['before']); state(row['after'])


def fingerprints(value, names):
    require(type(value) is dict and set(value) == set(names) and all(word(v, 64) for v in value.values()), 'closed SHA256 inventory')


def provenance(proof):
    require(type(proof) is dict and set(proof) == {'schema', 'status', 'archive_sha256', 'finite_sha256', 'public_source_sha256',
            'support_sha256', 'binary_sha256', 'helper_sha256', 'original', 'vm_modes', 'rows_per_vm', 'returns_per_vm',
            'exceptions_per_vm', 'selected_scalars_per_vm', 'input_unchanged', 'helpers_unchanged'}, 'provenance fields')
    require(proof['schema'] == 'SLIME_CONTACT_PROVENANCE_V1' and proof['status'] == 'PASS_ORIGINAL_CPU_COMPONENTS_ONLY' and
            proof['archive_sha256'] == JAR and proof['vm_modes'] == ['interpreter', 'default'], 'provenance identity')
    for name, count in (('rows_per_vm', 32), ('returns_per_vm', 24), ('exceptions_per_vm', 8)):
        require(type(proof[name]) is int and proof[name] == count, 'typed original count ' + name)
    require(type(proof['selected_scalars_per_vm']) is int and 0 < proof['selected_scalars_per_vm'] < 100000, 'bounded scalar count')
    require(proof['input_unchanged'] is True and proof['helpers_unchanged'] is True and word(proof['finite_sha256'], 64), 'content preservation')
    fingerprints(proof['public_source_sha256'], SOURCES)
    fingerprints(proof['support_sha256'], ('capture.py', 'classfile.py', 'ConstructorJson.java'))
    fingerprints(proof['binary_sha256'], ('client', 'java', 'javac', *LIBRARIES))
    require(proof['binary_sha256']['client'] == JAR and all(proof['binary_sha256'][name] == pin for name, pin in LIBRARIES.items()), 'original archive and SDK')
    fingerprints(proof['helper_sha256'], ('ConstructorJson.class', 'SlimeContactObservation.class',
        'SlimeContactObservation$Guard.class', 'SlimeContactObservation$Observer.class'))
    receipts = proof['original']
    require(type(receipts) is list and len(receipts) == 2, 'two fresh VM receipts')
    keys = {'exit', 'timeout_seconds', 'timed_out', 'pipe_capture_complete', 'reader_errors', 'output_overflow',
            'stdout_file', 'stderr_file', 'stdout_bytes', 'stderr_bytes', 'stdout_sha256', 'stderr_sha256', 'stdout_limit', 'stderr_limit'}
    for i, receipt in enumerate(receipts):
        require(type(receipt) is dict and set(receipt) == keys and type(receipt['exit']) is int and receipt['exit'] == 0 and
                type(receipt['timeout_seconds']) is int and receipt['timeout_seconds'] == 120 and receipt['timed_out'] is False and
                receipt['pipe_capture_complete'] is True and receipt['reader_errors'] == {} and receipt['output_overflow'] is False,
                'bounded original process completion')
        for stream, limit in (('stdout', 4194304), ('stderr', 1048576)):
            require(type(receipt[stream + '_limit']) is int and receipt[stream + '_limit'] == limit and
                    type(receipt[stream + '_bytes']) is int and 0 < receipt[stream + '_bytes'] <= limit and
                    receipt[stream + '_file'] == 'original-' + str(i) + '.' + stream and word(receipt[stream + '_sha256'], 64),
                    'bounded original stream hash')


def read_reference(directory=HERE):
    directory = Path(directory)
    proof = load(directory / 'provenance.json'); provenance(proof)
    require(digest(directory / 'finite.json') == proof['finite_sha256'], 'finite packet digest')
    for name, expected in proof['public_source_sha256'].items(): require(digest(directory / name) == expected, 'executed source ' + name)
    support = {'capture.py': HERE.parents[1] / 'client/controller/capture.py',
               'classfile.py': HERE.parent / 'player/classfile.py', 'ConstructorJson.java': HERE.parent / 'player/ConstructorJson.java'}
    for name, expected in proof['support_sha256'].items(): require(digest(support[name]) == expected, 'executed support ' + name)
    value = load(directory / 'finite.json')
    require(type(value) is dict and set(value) == {'schema', 'scope', 'rows'} and value['schema'] == SCHEMA and value['scope'] == SCOPE, 'finite identity')
    validate_rows(value['rows'])
    require(sum(row['exception'] == 'NONE' for row in value['rows']) == proof['returns_per_vm'] and
            sum(row['exception'] != 'NONE' for row in value['rows']) == proof['exceptions_per_vm'] and
            sum(scalars(row) for row in value['rows']) == proof['selected_scalars_per_vm'], 'actual finite counts')
    return value
