"""Portable admission of immutable four-VM Door reference evidence."""
import hashlib
from pathlib import Path
import observation as O

HERE, ROOT, JAR, need, exact, loads = O.HERE, O.ROOT, O.JAR, O.need, O.exact, O.loads
SUPPORT = {'capture.py': ROOT / 'tests/reference/client/controller/capture.py', 'classfile.py': ROOT / 'tests/reference/entity/player/classfile.py', 'ConstructorJson.java': ROOT / 'tests/reference/entity/player/ConstructorJson.java'}


def originals(activation=False):
    return ('ActivationObservation.java', '../DoorObservation.java', '../DoorJdi.java', 'capture_reference.py', 'profiles.tsv', 'class-names.txt', '../source-pins.json') if activation else ('DoorObservation.java', 'DoorJdi.java', 'capture_reference.py', 'profiles.tsv', 'class-names.txt', 'source-pins.json')


def processing(activation=False):
    return ('../observation.py', '../packet.py', '../export_reference.py', '../compare.py', 'compare.py') if activation else ('observation.py', 'packet.py', 'export_reference.py', 'compare.py')


def digest(path):
    path = Path(path); need(path.stat().st_size <= 16 * 1024 * 1024, 'bounded evidence file')
    return hashlib.sha256(path.read_bytes()).hexdigest()


def load(path):
    digest(path)
    return loads(Path(path).read_text(encoding='utf-8'))


def filename(path): return str(path).replace(chr(92), '/').rsplit('/', 1)[-1]


def receipt(value, activation=False):
    need(value['schema'] == ('DOOR_ACTIVATION_PRIVATE_CAPTURE_V1' if activation else 'DOOR_PRIVATE_CAPTURE_V1') and value['status'] == ('PASS_ORIGINAL_DOOR_ACTIVATION_COMPONENT_OBSERVATIONS' if activation else 'PASS_ORIGINAL_DOOR_COMPONENT_OBSERVATIONS') and type(value['profiles']) is int and value['profiles'] == (23 if activation else 58) and type(value['calls_per_vm']) is int and value['calls_per_vm'] == (25 if activation else 59) and value['vm_modes'] == ['ordinary-interpreter', 'JDI-interpreter', 'ordinary-default', 'JDI-default'] and exact(value['input_before_sha256'], value['input_after_sha256']) and exact(value['helper_before_sha256'], value['helper_after_sha256']), 'immutable complete four-VM capture')
    for kind in ('ordinary', 'debugger'):
        need(type(value[kind]) is list and len(value[kind]) == 2, 'two actual target VM roles')
        for process in value[kind]:
            need(type(process['exit']) is int and process['exit'] == 0 and process['timed_out'] is False and process['pipe_capture_complete'] is True and process['reader_errors'] == {} and process['output_overflow'] is False, 'bounded complete VM capture')


def read(directory=None, activation=False):
    directory = Path(directory) if directory is not None else HERE / 'activation' if activation else HERE
    proof = load(directory / 'provenance.json')
    need(type(proof) is dict and set(proof) == {'schema', 'scope', 'archive_sha256', 'original_sources', 'processing_sources', 'support_sources', 'finite_sha256', 'capture_sha256', 'raw_output_sha256'} and proof['schema'] == ('DOOR_ACT_PROVENANCE_V1' if activation else 'DOOR_PLACEMENT_PROVENANCE_V1') and proof['scope'] == O.SCOPES[activation] and proof['archive_sha256'] == JAR, 'closed Door provenance identity')
    for key, names in (('original_sources', originals(activation)), ('processing_sources', processing(activation))):
        need(type(proof[key]) is dict and set(proof[key]) == set(names), 'closed source inventory')
        for name, expected in proof[key].items(): need(digest(directory / name) == expected, 'bound source ' + name)
    need(type(proof['support_sources']) is dict and set(proof['support_sources']) == set(SUPPORT), 'closed support inventory')
    for name, path in SUPPORT.items(): need(digest(path) == proof['support_sources'][name], 'bound support ' + name)
    need(digest(directory / 'finite.json') == proof['finite_sha256'] and digest(directory / 'capture-receipt.json') == proof['capture_sha256'], 'actual retained capture and finite hashes')
    captured = load(directory / 'capture-receipt.json'); receipt(captured, activation)
    for name in originals(activation):
        values = [v for path, v in captured['input_before_sha256'].items() if filename(path) == filename(name)]
        need(len(values) == 1 and values[0] == proof['original_sources'][name], 'actually executed source ' + name)
    for name in SUPPORT:
        values = [v for path, v in captured['input_before_sha256'].items() if filename(path) == name]
        need(len(values) == 1 and values[0] == proof['support_sources'][name], 'actually executed support ' + name)
    need(JAR in captured['input_before_sha256'].values(), 'original archive was an actual pinned input')
    finite = load(directory / 'finite.json')
    need(type(finite) is dict and set(finite) == {'schema', 'scope', 'rows', 'raw_runs', 'traces', 'code_runs'} and finite['schema'] == ('DOOR_ACT_FINITE_V1' if activation else 'DOOR_PLACEMENT_FINITE_V1') and finite['scope'] == O.SCOPES[activation] and type(finite['raw_runs']) is list and len(finite['raw_runs']) == 4 and type(finite['traces']) is list and len(finite['traces']) == 2 and type(finite['code_runs']) is list and len(finite['code_runs']) == 2, 'finite four-VM shape')
    runs = [O.raw_rows(v, directory, activation) for v in finite['raw_runs']]
    pins = load(HERE / 'source-pins.json'); need(pins['archive']['sha256'] == JAR, 'pinned original classes')
    projected = []
    for i in range(2):
        O.code_records(finite['code_runs'][i], pins, activation)
        traces = finite['traces'][i]; need(type(traces) is list and len(traces) == len(runs[i*2+1]), 'complete passive event inventory')
        for rows in (runs[i*2], runs[i*2+1]): projected.append([O.project(row, observed, activation) for row, observed in zip(rows, traces)])
    need(all(exact(v, finite['rows']) for v in projected), 'all four original selected projections agree exactly')
    return finite
