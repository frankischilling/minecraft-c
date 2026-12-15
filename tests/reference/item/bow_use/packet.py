"""Java-free admission of finite original Bow use evidence."""
import hashlib
from pathlib import Path
from observation import HERE, ROOT, JAR, SCOPE, need, exact, loads, raw_rows, profiles, trace, code_records, project

ORIGINAL = ('BowObservation.java', 'BowJdi.java', 'capture_reference.py', 'profiles.tsv', 'class-names.txt', 'source-pins.json')
PROCESSING = ('observation.py', 'packet.py', 'export_reference.py')
SUPPORT = {
    'capture.py': ROOT / 'tests/reference/client/controller/capture.py',
    'classfile.py': ROOT / 'tests/reference/entity/player/classfile.py',
    'ConstructorJson.java': ROOT / 'tests/reference/entity/player/ConstructorJson.java',
    'arrow_observation.py': ROOT / 'tests/reference/entity/arrow_construction/observation.py',
}


def digest(path):
    path = Path(path); need(path.stat().st_size <= 16 * 1024 * 1024, 'bounded evidence member')
    return hashlib.sha256(path.read_bytes()).hexdigest()


def load(path):
    digest(path)
    return loads(Path(path).read_text(encoding='utf-8'))


def filename(path):
    return str(path).replace('\\', '/').rsplit('/', 1)[-1]


def receipt(value):
    need(value['schema'] == 'BOW_PRIVATE_CAPTURE_V1' and value['status'] == 'PASS_ORIGINAL_OBSERVATIONS_WITH_UNPAIRED_CONSTRUCTOR_ENTROPY' and
         type(value['profiles']) is int and value['profiles'] == 27 and type(value['calls_per_vm']) is int and value['calls_per_vm'] == 28 and
         value['vm_modes'] == ['ordinary-interpreter', 'JDI-interpreter', 'ordinary-default', 'JDI-default'] and
         exact(value['input_before_sha256'], value['input_after_sha256']) and exact(value['helper_before_sha256'], value['helper_after_sha256']), 'actual immutable four-VM capture')
    for kind in ('ordinary', 'debugger'):
        need(type(value[kind]) is list and len(value[kind]) == 2, 'two independent captured VM roles')
        for process in value[kind]:
            need(type(process['exit']) is int and process['exit'] == 0 and process['timed_out'] is False and process['pipe_capture_complete'] is True and
                 process['reader_errors'] == {} and process['output_overflow'] is False, 'bounded complete original VM process')


def read(directory=HERE):
    directory = Path(directory)
    proof = load(directory / 'provenance.json')
    need(type(proof) is dict and set(proof) == {'schema', 'scope', 'archive_sha256', 'original_sources', 'processing_sources', 'support_sources',
         'finite_sha256', 'capture_sha256', 'raw_output_sha256'} and proof['schema'] == 'BOW_USE_PROVENANCE_V1' and proof['scope'] == SCOPE and
         proof['archive_sha256'] == JAR, 'closed Bow evidence identity')
    for key, names in (('original_sources', ORIGINAL), ('processing_sources', PROCESSING)):
        need(type(proof[key]) is dict and set(proof[key]) == set(names), 'closed producer inventory')
        for name, expected in proof[key].items(): need(digest(directory / name) == expected, 'bound producer ' + name)
    need(type(proof['support_sources']) is dict and set(proof['support_sources']) == set(SUPPORT), 'closed support inventory')
    for name, path in SUPPORT.items(): need(digest(path) == proof['support_sources'][name], 'bound support ' + name)
    need(digest(directory / 'finite.json') == proof['finite_sha256'] and digest(directory / 'capture-receipt.json') == proof['capture_sha256'], 'retained original output identities')
    captured = load(directory / 'capture-receipt.json'); receipt(captured)
    for name in ORIGINAL:
        actual = [pin for path, pin in captured['input_before_sha256'].items() if filename(path) == name]
        need(len(actual) == 1 and actual[0] == proof['original_sources'][name], 'actually captured original producer ' + name)
    need(JAR in captured['input_before_sha256'].values(), 'actual supplied original archive fingerprint')
    finite = load(directory / 'finite.json')
    need(type(finite) is dict and set(finite) == {'schema', 'scope', 'rows', 'raw_runs', 'traces', 'code_runs'} and
         finite['schema'] == 'BOW_USE_FINITE_V1' and finite['scope'] == SCOPE and type(finite['raw_runs']) is list and len(finite['raw_runs']) == 4 and
         type(finite['traces']) is list and len(finite['traces']) == 2 and type(finite['code_runs']) is list and len(finite['code_runs']) == 2, 'finite four-VM schema')
    runs = [raw_rows(value, directory) for value in finite['raw_runs']]
    pins = load(directory / 'source-pins.json')
    need(pins['archive']['sha256'] == JAR, 'original class and Code authority')
    projected = []
    for index in range(2):
        code_records(finite['code_runs'][index], pins)
        traces = finite['traces'][index]; need(type(traces) is list and len(traces) == 28, 'complete passive call receipts')
        paired = runs[index * 2 + 1]
        for observed, row in zip(traces, paired): trace(observed, row)
        projected.append([project(row, observed) for row, observed in zip(paired, traces)])
        projected.append([project(row, observed) for row, observed in zip(runs[index * 2], traces)])
    need(all(exact(finite['rows'], value) for value in projected), 'four original deterministic projections agree exactly')
    return finite
