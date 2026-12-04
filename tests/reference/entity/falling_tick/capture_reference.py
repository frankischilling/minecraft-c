"""Capture four fresh unchanged-original target VMs without a graphical device."""
import argparse
import importlib.util
import json
import os
from pathlib import Path
import re
import shutil
import sys
import zipfile

sys.dont_write_bytecode = True
import packet as P
HERE, ROOT = P.HERE, P.ROOT


def module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    value = importlib.util.module_from_spec(spec); spec.loader.exec_module(value)
    return value


def inventory(path):
    return {str(p.relative_to(path)): P.digest(p) for p in sorted(path.rglob('*')) if p.is_file()}


def original_rows(text, pins):
    lines = text.splitlines()
    P.need(lines[-1] == 'FALLING_TICK_COMPLETE profiles=23 calls=30 network=0 native=0 writes=0 exec=0 GUI=0', 'Complete guarded original sequence')
    P.need([s for s in lines if s.startswith('CLASS ')] ==
           [f"CLASS {name} {pin['class_bytes']} {pin['class_sha256']}" for name, pin in pins['classes'].items()], 'Actual class origin/bytes')
    return P.rows([json.loads(s.partition(' ')[2]) for s in lines if s.startswith('FALLING_TICK_ORIGINAL ')], pins)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--client-jar', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    archive, output = args.client_jar.resolve(strict=True), args.output.resolve()
    P.need(output.is_relative_to((ROOT / '.local').resolve()) and output != ROOT / '.local' and not output.exists(), 'New isolated private child')
    P.need(P.digest(archive) == P.JAR, 'Unchanged supplied archive')
    output.mkdir()
    java, javac = [Path(shutil.which(name)).resolve(strict=True) for name in ('java', 'javac')]
    capture_path = ROOT / 'tests/reference/client/controller/capture.py'
    classfile_path = ROOT / 'tests/reference/entity/player/classfile.py'
    capture, classfile = module('falling_bounded_capture', capture_path), module('falling_classfile', classfile_path)
    names = (HERE / 'class-names.txt').read_text().splitlines()
    with zipfile.ZipFile(archive) as jar:
        P.need(len(jar.namelist()) == len(set(jar.namelist())) and
               not any(n.startswith(('FallingTickObservation', 'FallingTickJdi')) or n == 'ConstructorJson.class' for n in jar.namelist()), 'Original archive inventory')
        pins = {'archive': {'bytes': archive.stat().st_size, 'sha256': P.JAR},
                'classes': {name: classfile.parse_class(jar.read(name + '.class')) for name in names}}
    (output / 'source-pins.json').write_text(json.dumps(pins, indent=2) + '\n', encoding='utf-8', newline='\n')
    inputs = [archive, java, javac, capture_path, classfile_path, *[HERE / name for name in P.SOURCES], output / 'source-pins.json']
    before = {str(p): P.digest(p) for p in inputs}
    classes = output / 'classes'; classes.mkdir()
    environment = os.environ.copy()
    for name in ('JAVA_TOOL_OPTIONS', '_JAVA_OPTIONS', 'JDK_JAVA_OPTIONS'): environment.pop(name, None)
    report = {'schema': 'FALLING_TICK_PRIVATE_CAPTURE_V1', 'status': 'FAIL', 'input_before_sha256': before}
    helper_before = None
    try:
        for name, tool in (('java', java), ('javac', javac)):
            receipt = capture.capture([str(tool), '-version'], output, name, 15, environment)
            report[name] = receipt; capture.require_success(receipt)
            text = ''.join((output / receipt[k]).read_text() for k in ('stdout_file', 'stderr_file'))
            P.need(re.search(r'(?:version "|javac )17\.', text), 'JDK17 tools')
        classpath = os.pathsep.join(map(str, (classes, archive)))
        receipt = capture.capture([str(javac), '--add-modules', 'jdk.jdi', '-Xlint:all', '-Werror', '-encoding', 'UTF-8',
            '-classpath', classpath, '-d', str(classes), str(HERE / 'FallingTickObservation.java'),
            str(HERE / 'FallingTickJdi.java'), str(HERE / '../mob_tick/ConstructorJson.java')], output, 'compile', 45, environment)
        report['compile'] = receipt; capture.require_success(receipt, empty_stderr=True)
        helper_before = inventory(classes); report['helper_before_sha256'] = helper_before
        raw_runs, journals, codes = [], [], []
        report['ordinary'], report['debugger'] = [], []
        common = ['-Xverify:all', '-Xmx512m', '-Djava.awt.headless=true', '-Djava.security.manager=allow',
                  '--add-opens=java.base/java.util=ALL-UNNAMED', '--add-opens=java.base/java.lang=ALL-UNNAMED']
        for index, mode in enumerate(('interpreter', 'default')):
            work = output / ('ordinary-work-' + str(index)); work.mkdir()
            receipt = capture.capture([str(java), *(['-Xint'] if index == 0 else []), *common, '-classpath', classpath,
                'FallingTickObservation', str(archive), str(work), str(HERE / 'profiles.tsv'), str(HERE / 'class-names.txt')],
                output, 'ordinary-' + str(index), 150, environment, work)
            report['ordinary'].append(receipt); capture.require_success(receipt)
            raw_runs.append(original_rows((output / receipt['stdout_file']).read_text(), pins))
        for index, mode in enumerate(('interpreter', 'default')):
            folder = output / ('debugger-' + str(index)); folder.mkdir(); work = folder / 'work'; work.mkdir()
            receipt = capture.capture([str(java), '--add-modules', 'jdk.jdi', '-Xmx512m', '-classpath', classpath,
                'FallingTickJdi', str(java.parent.parent), classpath, str(archive), str(work), str(HERE / 'profiles.tsv'),
                str(HERE / 'class-names.txt'), str(folder), mode, str(P.CALL_COUNT)], output, 'debugger-' + str(index), 240, environment)
            report['debugger'].append(receipt); capture.require_success(receipt, empty_stderr=True)
            raw_runs.append(original_rows((folder / 'target.stdout').read_text(), pins))
            events = [json.loads(s) for s in (folder / 'journal.jsonl').read_text().splitlines()]
            journals.append([e for e in events if e['event'] == 'call'])
            codes.append([e for e in events if e['event'] == 'code'])
            P.codes(codes[-1], pins)
            P.need(len(journals[-1]) == P.CALL_COUNT, 'Complete passive calls')
            for i, (journal, raw) in enumerate(zip(journals[-1], raw_runs[-1])):
                P.need(journal['call'] == i, 'Actual passive sequence'); P.trace(journal, raw)
        P.need(all(P.equal([P.common(r) for r in raw_runs[0]], [P.common(r) for r in run]) for run in raw_runs[1:]), 'Four fresh VM selected state equality')
        data = {'schema': 'FALLING_TICK_FINITE_V1', 'producer_sha256': {name: P.digest(HERE / name) for name in P.SOURCES},
                'source_pins_sha256': P.digest(output / 'source-pins.json'), 'raw_runs': raw_runs, 'traces': journals, 'codes': codes}
        (output / 'finite.json').write_text(json.dumps(data, separators=(',', ':')) + '\n', encoding='utf-8', newline='\n')
        report.update(status='PASS', profiles=P.PROFILE_COUNT, calls_per_vm=P.CALL_COUNT, roles=['ordinary-interpreter', 'ordinary-default', 'JDI-interpreter', 'JDI-default'])
    finally:
        report['input_after_sha256'] = {str(p): P.digest(p) for p in inputs}
        report['helper_after_sha256'] = inventory(classes)
        unchanged = before == report['input_after_sha256'] and (helper_before is None or helper_before == report['helper_after_sha256'])
        if not unchanged: report['status'] = 'FAIL'
        (output / 'capture.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8', newline='\n')
        P.need(unchanged, 'Original/helper/recipe inputs stayed unchanged')
    print('Original Falling Sand qualification PASS:', output / 'capture.json')


if __name__ == '__main__':
    main()
