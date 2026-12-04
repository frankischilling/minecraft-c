"""Capture one guarded original controller/Button/Iron Door scheduled pulse."""
import argparse
import importlib.util
import json
import os
from pathlib import Path
import shutil
import sys
import zipfile
sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
DOOR = ROOT / 'tests/reference/item/door_placement'
SPEC = importlib.util.spec_from_file_location('pulse_original_tools', DOOR / 'capture_reference.py')
C = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(C)
EXTRA = ('oi', 'ob', 'os', 'qy', 'ei')
COMPLETE = 'IRON_DOOR_PULSE_COMPLETE profiles=1 calls=8 network=0 native=0 rejected_writes=0 exec=0 ticks=0 GUI=0 forced_release=0'


def rows(text):
    values = [json.loads(line[len('IRON_DOOR_PULSE '):]) for line in text.splitlines() if line.startswith('IRON_DOOR_PULSE ')]
    C.need(len(values) == 8 and all(type(v['step']) is int and v['step'] == i and v['returned'] is True for i, v in enumerate(values)), 'eight actual complete sequence calls')
    return values


def write(path, value): path.write_text(json.dumps(value, indent=2) + '\n', encoding='utf-8', newline='\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--client-jar', type=Path, required=True)
    parser.add_argument('--library-root', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    jar = args.client_jar.resolve(strict=True); output = args.output.resolve(); private = (ROOT / '.local').resolve()
    C.need(output.is_relative_to(private) and output != private and not output.exists(), 'new private child')
    output.mkdir(); java, javac = [Path(shutil.which(n)).resolve(strict=True) for n in ('java', 'javac')]
    libraries = [(args.library_root / n).resolve(strict=True) for n in C.LIBRARIES]
    C.need(C.digest(jar) == C.CLIENT and all(C.digest(p) == h for p, h in zip(libraries, C.LIBRARIES.values())), 'actual pinned client and libraries')
    capture = C.module('pulse_bounded_capture', ROOT / 'tests/reference/client/controller/capture.py')
    classfile = C.module('pulse_classfile', ROOT / 'tests/reference/entity/player/classfile.py')
    canonical = DOOR / 'source-pins.json'; shared = json.loads(canonical.read_text(encoding='utf-8'))
    with zipfile.ZipFile(jar) as archive:
        C.need(len(archive.namelist()) == len(set(archive.namelist())) and not any(n.startswith(('PulseObservation', 'PulseJdi', 'DoorObservation', 'ConstructorJson')) for n in archive.namelist()), 'no archive/helper collision')
        pins = {'archive': {'bytes': jar.stat().st_size, 'sha256': C.CLIENT}, 'shared_classes_sha256': C.digest(canonical), 'classes': {n: classfile.parse_class(archive.read(n + '.class')) for n in EXTRA}}
        C.need(all(classfile.parse_class(archive.read(n + '.class')) == pin for n, pin in shared['classes'].items()), 'shared pins equal untouched archive')
    write(output / 'source-pins.json', pins)
    names = output / 'class-names.txt'; names.write_text('\n'.join((*shared['classes'], *EXTRA)) + '\n', encoding='ascii', newline='\n')
    sources = [HERE / n for n in ('PulseObservation.java', 'PulseJdi.java', 'profiles.tsv', 'capture_reference.py')] + [DOOR / 'DoorObservation.java']
    support = [DOOR / 'capture_reference.py', canonical, ROOT / 'tests/reference/client/controller/capture.py', ROOT / 'tests/reference/entity/player/classfile.py', ROOT / 'tests/reference/entity/player/ConstructorJson.java']
    inputs = [jar, java, javac, *libraries, *sources, *support, names, output / 'source-pins.json']; before = {str(p): C.digest(p) for p in inputs}
    producer = output / 'producer'; producer.mkdir()
    for p in sources: shutil.copyfile(p, producer / p.name)
    classes = output / 'classes'; classes.mkdir(); environment = os.environ.copy()
    for n in ('JAVA_TOOL_OPTIONS', '_JAVA_OPTIONS', 'JDK_JAVA_OPTIONS', 'CLASSPATH'): environment.pop(n, None)
    report = {'schema': 'IRON_DOOR_PULSE_CAPTURE_V1', 'status': 'FAIL', 'input_before_sha256': before}; helpers = None
    try:
        for n, tool in (('java', java), ('javac', javac)):
            rec = capture.capture([str(tool), '-version'], output, n, 15, environment); report[n] = rec; capture.require_success(rec)
            C.need('17.' in ''.join((output / rec[k]).read_text() for k in ('stdout_file', 'stderr_file')), 'JDK17 tools')
        cp = os.pathsep.join(map(str, (classes, jar, *libraries)))
        rec = capture.capture([str(javac), '--add-modules', 'jdk.jdi', '-encoding', 'UTF-8', '-classpath', cp, '-d', str(classes), str(HERE / 'PulseObservation.java'), str(HERE / 'PulseJdi.java'), str(DOOR / 'DoorObservation.java'), str(support[-1])], output, 'compile', 45, environment)
        report['compile'] = rec; capture.require_success(rec, empty_stderr=True); helpers = C.inventory(classes); report['helper_before_sha256'] = helpers
        values = []; report['ordinary'] = []; report['debugger'] = []
        for i, mode in enumerate(('interpreter', 'default')):
            work = output / ('work-' + str(i)); work.mkdir()
            command = [str(java), *(['-Xint'] if i == 0 else []), '-Xverify:all', '-Xmx512m', '-Djava.awt.headless=true', '-Djava.security.manager=allow', '--add-opens=java.base/java.util=ALL-UNNAMED', '--add-opens=java.base/java.lang=ALL-UNNAMED', '-classpath', cp, 'PulseObservation', str(jar), str(work), str(HERE / 'profiles.tsv'), str(names)]
            rec = capture.capture(command, output, 'ordinary-' + str(i), 180, environment, work); report['ordinary'].append(rec); capture.require_success(rec)
            stdout = (output / rec['stdout_file']).read_text(encoding='utf-8'); C.need(stdout.splitlines()[-1] == COMPLETE, 'complete guarded original'); values.append(rows(stdout)); write(output / ('ordinary-' + str(i) + '.json'), values[-1])
            folder = output / ('debugger-' + str(i)); folder.mkdir(); work = folder / 'work'; work.mkdir()
            rec = capture.capture([str(java), '--add-modules', 'jdk.jdi', '-Xmx512m', '-classpath', cp, 'PulseJdi', str(java.parent.parent), cp, str(jar), str(work), str(HERE / 'profiles.tsv'), str(names), str(folder), mode, 'PulseObservation', '8'], output, 'debugger-' + str(i), 240, environment)
            report['debugger'].append(rec); capture.require_success(rec, empty_stderr=True); stdout = (folder / 'target.stdout').read_text(encoding='utf-8'); C.need(stdout.splitlines()[-1] == COMPLETE, 'complete guarded passive target'); values.append(rows(stdout)); write(output / ('debugger-' + str(i) + '.json'), values[-1])
        C.need(all(values[0] == v for v in values[1:]), 'all four independent original sequence observations agree')
        report.update(status='PASS_ORIGINAL_IRON_DOOR_PULSE', profiles=1, calls_per_vm=8, vm_modes=['ordinary-interpreter', 'JDI-interpreter', 'ordinary-default', 'JDI-default'], limits='Prepared genuine local World/Player/canonical loaded Chunks; original controller activation, scheduling, due-time drain and Iron Door callbacks; authored clock progression; no forced release, tick-loop, GUI or audio qualification.')
    finally:
        report['input_after_sha256'] = {str(p): C.digest(p) for p in inputs}; report['helper_after_sha256'] = C.inventory(classes)
        unchanged = before == report['input_after_sha256'] and (helpers is None or helpers == report['helper_after_sha256'])
        if not unchanged: report['status'] = 'FAIL'
        write(output / 'capture.json', report); C.need(unchanged, 'all executed inputs and helpers remain unchanged')
    print('Original Iron Door pulse:', output / 'capture.json')


if __name__ == '__main__': main()
