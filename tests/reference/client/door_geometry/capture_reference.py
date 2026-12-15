"""Repeat CPU-only Door calls on the unchanged Beta JAR in two fresh VMs."""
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
JAR = 'af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c'


def module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    value = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(value)
    return value


C = module('door_capture', HERE.parent / 'controller/capture.py')
I = module('door_classfile', HERE.parent / 'controller/classfile.py')
P = module('door_world', HERE.parent / 'picking/observe.py')


def inventory(root):
    return {p.relative_to(root).as_posix(): C.digest(p) for p in root.rglob('*') if p.is_file()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--jar', type=Path, required=True)
    parser.add_argument('--libraries', type=Path, default=Path(os.environ.get('APPDATA', '')) / '.minecraft/libraries')
    parser.add_argument('--java', default=shutil.which('java'))
    parser.add_argument('--javac', default=shutil.which('javac'))
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    jar = args.jar.resolve(strict=True)
    C.ensure(C.digest(jar) == JAR, 'verified unchanged original archive')
    libraries = [(args.libraries / name).resolve(strict=True) for name in P.LIBRARIES]
    C.ensure(all(C.digest(p) == pin for p, pin in zip(libraries, P.LIBRARIES.values())), 'pinned libraries')
    java, javac = [Path(shutil.which(n) or n).resolve(strict=True) for n in (args.java, args.javac)]
    C.ensure(java.parent == javac.parent, 'matching observation JDK')
    jdk = java.parent.parent
    jvm = java.parent / 'server/jvm.dll'
    if not jvm.is_file():
        jvm = jdk / 'lib/server/libjvm.so'
    authored = [HERE / n for n in ('DoorObservation.java', 'profiles.txt', 'capture_reference.py')]
    inputs = [jar, *libraries, java, javac, jdk / 'lib/modules', jvm.resolve(strict=True), *authored,
              HERE.parent / 'controller/capture.py', HERE.parent / 'controller/classfile.py',
              HERE.parent / 'picking/observe.py', ROOT / 'tests/tools/client/test_picking.py',
              *java.parent.glob('*.dll')]
    before = {str(p.resolve()): C.digest(p) for p in sorted(set(inputs))}
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    classes = output / 'classes'
    classes.mkdir()
    for path in authored:
        shutil.copy2(path, output / path.name)
    report = dict(status='FAIL', inputs_before=before, runs=[],
                  scope='40 genuine saved-World/EW/CV/NW calls per ordinary VM; no GL, display, gameplay, query trace or performance claim')
    env = os.environ.copy()
    for name in ('JAVA_TOOL_OPTIONS', '_JAVA_OPTIONS', 'JDK_JAVA_OPTIONS'):
        env.pop(name, None)
    try:
        with zipfile.ZipFile(jar) as archive:
            pins = dict(client_jar_sha256=JAR, classes={name: I.inspect_class(archive.read(name + '.class'))
                        for name in ('cv', 'le', 'uu', 'ew', 'nw')})
        (output / 'source-pins.json').write_text(json.dumps(pins, indent=2) + '\n', encoding='utf-8', newline='\n')
        if (HERE / 'source-pins.json').is_file():
            C.ensure(pins == json.loads((HERE / 'source-pins.json').read_text()), 'all class and method Code pins')
        for name, tool in (('java', java), ('javac', javac)):
            result = C.capture([str(tool), '-version'], output, name, 10, env)
            C.require_success(result)
            version = (output / result['stdout_file']).read_text() + (output / result['stderr_file']).read_text()
            C.ensure('17.0.17' in version, 'qualified JDK17.0.17')
            report[name + '_version'] = version
        cp = os.pathsep.join(map(str, [classes, jar, *libraries]))
        C.require_success(C.capture([str(javac), '-encoding', 'UTF-8', '-cp', cp, '-d', str(classes),
                                    str(HERE / 'DoorObservation.java')], output, 'compile', 30, env), empty_stderr=True)
        report['helpers_before'] = inventory(classes)
        C.ensure(set(report['helpers_before']) == {'DoorObservation.class', 'DoorObservation$1.class'}, 'authored helpers only')
        rows, stdout = [], []
        for repeat in range(2):
            out = output / ('ordinary-' + str(repeat))
            out.mkdir()
            world = out / 'world'
            P.world(world)
            prior = inventory(world)
            result = C.capture([str(java), '-Xint', '-Xverify:all', '-Xmx256m', '-Djava.awt.headless=true',
                                '-Djava.security.manager=allow', '-cp', cp, 'DoorObservation', str(jar),
                                str(world), str(HERE / 'profiles.txt')], out, 'original', 90, env, out)
            report['runs'].append(dict(capture=result, world_before=prior, world_after=inventory(world)))
            C.require_success(result)
            C.ensure({k: v for k, v in prior.items() if k != 'session.lock'} ==
                     {k: v for k, v in inventory(world).items() if k != 'session.lock'}, 'unchanged saved World except session lock')
            raw = (out / result['stdout_file']).read_bytes()
            stdout.append(raw)
            lines = raw.decode('ascii').splitlines()
            rows.append([line for line in lines if line.startswith('DOOR\t')])
            C.ensure(len(rows[-1]) == 40 and len([s for s in lines if s.startswith('DOOR_GUARD source network=0 native=0 denied-writes=0 execs=0 ')]) == 1 and
                     'DOOR_GUARD controls network=2 native=1 denied-writes=1 execs=1' in lines and
                     len([s for s in lines if s.startswith('DOOR_COMPLETE rows=40 ')]) == 1,
                     '40 complete calls, source guards and five intentional denial controls')
        C.ensure(stdout[0] == stdout[1], 'two fresh ordinary VMs agree byte for byte')
        (output / 'selected.txt').write_text('\n'.join(rows[0]) + '\n', encoding='ascii', newline='\n')
        if (HERE / 'selected.txt').is_file():
            C.ensure((HERE / 'selected.txt').read_bytes() == (output / 'selected.txt').read_bytes(), 'retained original product repeats')
        report.update(status='PASS', profiles=40, ordinary_fresh_vms=2, selected_sha256=C.digest(output / 'selected.txt'))
    finally:
        report['inputs_after'] = {p: C.digest(Path(p)) for p in before}
        report['helpers_after'] = inventory(classes)
        C.ensure(before == report['inputs_after'] and report.get('helpers_before') == report['helpers_after'], 'source/helper inputs unchanged')
        (output / 'capture.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8', newline='\n')
    C.ensure(report['status'] == 'PASS', 'completed original cohort')
    print('PASS: 40 Door calls x 2 ordinary VMs; ' + str(output / 'capture.json'))


if __name__ == '__main__':
    main()
