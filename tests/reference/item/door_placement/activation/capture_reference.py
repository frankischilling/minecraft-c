"""Private Door use qualification; untouched client and passive JDI only."""
import argparse
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import re
import shutil
import sys
import zipfile

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[4]
JAR = Path('C:/Users/admin/minecraft/b1.7.3.jar')
CLIENT = 'af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c'
LIBRARIES = {
    'org/lwjgl/lwjgl/lwjgl/2.9.0/lwjgl-2.9.0.jar': 'c5fb453896fb511a7f949090795c79773f6d6c92e4d13d1f3100f4b2e331471a',
    'org/lwjgl/lwjgl/lwjgl_util/2.9.0/lwjgl_util-2.9.0.jar': '474c2ca620f4147c72db9fa582993688d3c9bca5aed9d9e937ec4fa89b3c2fad',
    'net/java/jinput/jinput/2.0.5/jinput-2.0.5.jar': '79b5a4f5829e1a49a415711f7fb8eb5b9ad22defa72929fda2da96ec30d3f018',
    'net/java/jutils/jutils/1.0.0/jutils-1.0.0.jar': 'c3334ff39cf0ab3b54925619101054c90098b7c733b1e7834c7b75e4c41e84a5',
}
CLASSES = ('hu', 'le', 'uu', 'ln', 'iz', 'gm', 'fd', 'lm', 'wi', 'ok', 'dc', 'gs', 'ls', 'st', 'eb', 'xi', 'vr', 'jl', 'in')


def need(value, message):
    if not value: raise ValueError(message)


def digest(path):
    with Path(path).open('rb') as source: return hashlib.file_digest(source, 'sha256').hexdigest()


def module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    value = importlib.util.module_from_spec(spec); spec.loader.exec_module(value)
    return value


def inventory(path):
    return {p.relative_to(path).as_posix(): digest(p) for p in sorted(path.rglob('*')) if p.is_file()}


def rows(text):
    result = [json.loads(line[len('DOOR_ACT '):]) for line in text.splitlines() if line.startswith('DOOR_ACT ')]
    expected = [(p[0], step, p) for p in profiles() for step in range(p[10])]
    need(len(result) == len(expected) == 25, 'complete raw original call inventory')
    for call, (row, (case, step, profile)) in enumerate(zip(result, expected)):
        need(row['schema'] == 'DOOR_ACT_RAW_V1' and row['call'] == call and row['case'] == case and row['step'] == step and row['input'] == profile,
             'actual ordered original identity')
    return result


def profiles():
    result = [[int(word) for word in line.split()] for line in (HERE / 'profiles.tsv').read_text().splitlines()]
    need(len(result) == 23 and all(len(row) == 12 and row[0] == i for i, row in enumerate(result)), 'profile input transport')
    return result


def stable(value):
    """Runtime-specific exception text is retained raw and excluded from pairing."""
    if isinstance(value, list): return [stable(v) for v in value]
    if not isinstance(value, dict): return value
    return {k: stable(v) for k, v in value.items() if k != 'exception_message'}


def main():
    global JAR
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--client-jar', type=Path, required=True)
    parser.add_argument('--library-root', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    JAR = args.client_jar.resolve(strict=True)
    output = args.output.resolve()
    private = (ROOT / '.local').resolve()
    need(output.is_relative_to(private) and output != private and not output.exists(), 'new isolated private child')
    output.mkdir()
    java, javac = [Path(shutil.which(name)).resolve(strict=True) for name in ('java', 'javac')]
    library_root = args.library_root.resolve(strict=True)
    libraries = [(library_root / name).resolve(strict=True) for name in LIBRARIES]
    need(digest(JAR) == CLIENT and all(digest(path) == pin for path, pin in zip(libraries, LIBRARIES.values())), 'original archive and SDK')
    support = {'capture.py': ROOT / 'tests/reference/client/controller/capture.py',
               'classfile.py': ROOT / 'tests/reference/entity/player/classfile.py',
               'ConstructorJson.java': ROOT / 'tests/reference/entity/player/ConstructorJson.java'}
    capture = module('door_bounded_capture', support['capture.py'])
    classfile = module('door_classfile', support['classfile.py'])
    with zipfile.ZipFile(JAR) as archive:
        need(len(archive.namelist()) == len(set(archive.namelist())), 'unique original archive names')
        need(not any(name.startswith(('DoorObservation', 'DoorJdi')) or name == 'ConstructorJson.class' for name in archive.namelist()), 'no helper/archive collision')
        pins = {'archive': {'bytes': JAR.stat().st_size, 'sha256': CLIENT},
                'classes': {name: classfile.parse_class(archive.read(name + '.class')) for name in CLASSES}}
    (output / 'source-pins.json').write_text(json.dumps(pins, indent=2) + '\n', encoding='utf-8', newline='\n')
    names = output / 'class-names.txt'; names.write_text('\n'.join(CLASSES) + '\n', encoding='ascii', newline='\n')
    sources = [HERE / 'ActivationObservation.java', HERE.parent / 'DoorObservation.java', HERE.parent / 'DoorJdi.java', HERE / 'profiles.tsv', HERE / 'capture_reference.py']
    inputs = [JAR, java, javac, *libraries, *support.values(), *sources, names, output / 'source-pins.json']
    before = {str(path): digest(path) for path in inputs}
    classes = output / 'classes'; classes.mkdir()
    producer = output / 'producer'; producer.mkdir()
    for source in sources: shutil.copyfile(source, producer / source.name)
    environment = os.environ.copy()
    for name in ('JAVA_TOOL_OPTIONS', '_JAVA_OPTIONS', 'JDK_JAVA_OPTIONS'): environment.pop(name, None)
    report = {'schema': 'DOOR_ACTIVATION_PRIVATE_CAPTURE_V1', 'status': 'FAIL', 'input_before_sha256': before}
    helpers = None
    try:
        for name, tool in (('java', java), ('javac', javac)):
            receipt = capture.capture([str(tool), '-version'], output, name, 15, environment)
            report[name] = receipt; capture.require_success(receipt)
            text = ''.join((output / receipt[key]).read_text() for key in ('stdout_file', 'stderr_file'))
            need(re.search(r'(?:version "|javac )17\.', text) is not None, 'JDK17 tools')
        classpath = os.pathsep.join(map(str, (classes, JAR, *libraries)))
        receipt = capture.capture([str(javac), '--add-modules', 'jdk.jdi', '-encoding', 'UTF-8', '-classpath', classpath, '-d', str(classes),
            str(HERE / 'ActivationObservation.java'), str(HERE.parent / 'DoorObservation.java'), str(HERE.parent / 'DoorJdi.java'), str(support['ConstructorJson.java'])], output, 'compile', 45, environment)
        report['compile'] = receipt; capture.require_success(receipt, empty_stderr=True)
        helpers = inventory(classes); report['helper_before_sha256'] = helpers
        observed = []; runs = []; debug = []
        for index, mode in enumerate(('interpreter', 'default')):
            work = output / ('work-' + str(index)); work.mkdir()
            command = [str(java), *(['-Xint'] if index == 0 else []), '-Xverify:all', '-Xmx512m', '-Djava.awt.headless=true',
                '-Djava.security.manager=allow', '--add-opens=java.base/java.util=ALL-UNNAMED', '--add-opens=java.base/java.lang=ALL-UNNAMED',
                '-classpath', classpath, 'ActivationObservation', str(JAR), str(work), str(HERE / 'profiles.tsv'), str(names)]
            receipt = capture.capture(command, output, 'ordinary-' + str(index), 180, environment, work)
            runs.append(receipt); report['ordinary'] = runs; capture.require_success(receipt)
            stdout = (output / receipt['stdout_file']).read_text(encoding='utf-8')
            need(stdout.splitlines()[-1] == 'DOOR_ACT_COMPLETE cases=23 calls=25 network=0 native=0 rejected_writes=0 exec=0 ticks=0 GUI=0', 'complete guarded original')
            need([line for line in stdout.splitlines() if line.startswith('CLASS ')] ==
                 ['CLASS ' + name + ' ' + str(pin['class_bytes']) + ' ' + pin['class_sha256'] for name, pin in pins['classes'].items()], 'actual class origins')
            observed.append(rows(stdout))
            (output / ('ordinary-' + str(index) + '.json')).write_text(json.dumps(observed[-1], indent=2) + '\n', encoding='utf-8', newline='\n')
            folder = output / ('debugger-' + str(index)); folder.mkdir(); work = folder / 'work'; work.mkdir()
            receipt = capture.capture([str(java), '--add-modules', 'jdk.jdi', '-Xmx512m', '-classpath', classpath, 'DoorJdi', str(java.parent.parent),
                classpath, str(JAR), str(work), str(HERE / 'profiles.tsv'), str(names), str(folder), mode, 'ActivationObservation', '25'], output, 'debugger-' + str(index), 240, environment)
            debug.append(receipt); report['debugger'] = debug; capture.require_success(receipt, empty_stderr=True)
            stdout = (folder / 'target.stdout').read_text(encoding='utf-8')
            need(stdout.splitlines()[-1] == 'DOOR_ACT_COMPLETE cases=23 calls=25 network=0 native=0 rejected_writes=0 exec=0 ticks=0 GUI=0', 'complete guarded JDI original')
            observed.append(rows(stdout))
            (output / ('debugger-' + str(index) + '.json')).write_text(json.dumps(observed[-1], indent=2) + '\n', encoding='utf-8', newline='\n')
        need(all(stable(observed[0]) == stable(value) for value in observed[1:]), 'all independent original deterministic observations agree')
        report.update(status='PASS_ORIGINAL_DOOR_ACTIVATION_COMPONENT_OBSERVATIONS', profiles=23, calls_per_vm=25,
                      vm_modes=['ordinary-interpreter', 'JDI-interpreter', 'ordinary-default', 'JDI-default'],
                      source_sha256={path.name: digest(path) for path in sources},
                      limits='Prepared LE activation and left-click calls on a genuinely placed Door; actual metadata/effect/exception order and Player identity; no tick, audio, GUI or sustained gameplay claim.')
    finally:
        report['input_after_sha256'] = {str(path): digest(path) for path in inputs}
        report['helper_after_sha256'] = inventory(classes)
        unchanged = before == report['input_after_sha256'] and (helpers is None or helpers == report['helper_after_sha256'])
        if not unchanged: report['status'] = 'FAIL'
        (output / 'capture.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8', newline='\n')
        need(unchanged, 'all executed original inputs and authored helpers remain unchanged')
    print('Private original Door qualification:', output / 'capture.json')


if __name__ == '__main__': main()
