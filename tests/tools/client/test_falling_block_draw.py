"""Real hidden-context Falling Sand draws and independent original observations.

Native matrices/lighting are the display's source semantics; its actual host
shader remains separate. Reflection-replaced short Java arrays are unpaired.
"""
import argparse
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[3]
REFERENCE = ROOT / 'tests/reference/client/falling_block_draw'


def need(value, message):
    if not value:
        raise ValueError(message)


def module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    value = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(value)
    return value


def hashes(paths):
    return {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(set(paths))}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--executable', type=Path)
    parser.add_argument('--work-dir', type=Path)
    parser.add_argument('--self-test', action='store_true')
    args = parser.parse_args()
    if args.self_test:
        need(args.executable is None and args.work_dir is None, 'Pure controls accept no native inputs')
        flags = ['-B', *(['-O'] * sys.flags.optimize)]
        subprocess.run([sys.executable, *flags, str(REFERENCE / 'compare.py'), '--self-test'], check=True)
        mesa = module('falling_mesa_original', REFERENCE / 'mesa/compare.py')
        mesa.read()
        return
    need(args.executable is not None and args.work_dir is not None, 'Native executable and artifact directory required')
    executable = args.executable.resolve(strict=True)
    args.work_dir.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix='falling-block-draw-', dir=args.work_dir.resolve()))
    authored = module('falling_authored_world', Path(__file__).with_name('test_creature_draw.py'))
    process = module('falling_bounded_process', ROOT / 'tests/reference/client/statistics/support.py')
    png = module('falling_authored_png', Path(__file__).with_name('test_startup.py')).authored_png
    assets = output / 'assets'
    authored.authored_assets(assets)
    (assets / 'terrain.png').write_bytes(png(256, 256, lambda x, y: (x, y, x ^ y, 255)))
    authored.authored_world(output / 'world')
    environment = os.environ.copy()
    environment['ALSOFT_DRIVERS'] = 'null'
    for key in ('APPDATA', 'HOME', 'XDG_DATA_HOME', 'XDG_CONFIG_HOME', 'XDG_CACHE_HOME'):
        directory = output / key.lower()
        directory.mkdir()
        environment[key] = str(directory)
    inputs = [Path(__file__).resolve(), executable, ROOT / 'CMakeLists.txt']
    for directory in (ROOT / 'src', ROOT / 'include', ROOT / 'cmake', ROOT / 'tests/client',
                      ROOT / 'tests/tools', REFERENCE, assets, output / 'world'):
        inputs.extend(p for p in directory.rglob('*') if p.is_file() and '__pycache__' not in p.parts)
    for pattern in ('*.dll', '*.so', '*.so.*'):
        inputs.extend(executable.parent.glob(pattern))
    before = hashes(inputs)
    report = {'status': 'FAIL', 'input_before_sha256': before,
              'scope': '23 original/native source-state pairs; real native draws; separate native extent and backend shader controls'}
    try:
        command = [str(executable), str(ROOT / 'tests/client/startup/fixtures'), str(assets),
                   str(output / 'world'), str(REFERENCE / 'profiles.tsv'), str(output / 'native.ndjson')]
        report['command'] = command
        result = process.run_bounded(command, output, 'native', timeout=90, limit=1048576,
                                     env=environment)
        report.update(exit=result.returncode, capture=result.capture_report)
        need(result.returncode == 0, 'Native Falling Sand draw assertions failed')
        stdout, stderr = result.stdout.decode('utf-8'), result.stderr.decode('utf-8')
        lines = stdout.splitlines()
        footer = re.fullmatch(r'Falling Block draw: (\d+) checks;23 paired source calls;1 unpaired native extent control;checked terminal cleanup', lines[-1] if lines else '')
        need(footer is not None and lines.count('But..') == 24 and
             lines.count('151 recipes') == 1 and lines.count('16 achievements') == 1 and
             lines.count(lines[-1]) == 1 and
             all(line in ('151 recipes', '16 achievements', 'But..', lines[-1]) for line in lines),
             'Actual assertions, 24 source normal diagnostics, and terminal cleanup')
        need(stderr in ('', '[ALSOFT] (WW) No capture backend available!\n'),
             'No undeclared native diagnostic')
        report['native_checks'] = int(footer[1])
        dispatch = json.loads((output / 'native.ndjson.dispatch.json').read_text())
        need(dispatch == dict(ordinary_TH_dispatch=True, actual_GN=True, source_return_pc=83,
                              real_batches=1, vertices=36, words=288, post_returned=True,
                              checked_retired=True), 'Actual ordinary RenderManager dispatch and checked retirement')
        report['ordinary_dispatch'] = dispatch
        attribute_path = output / 'native.ndjson.attributes.ndjson'
        attributes = [json.loads(line) for line in attribute_path.read_text().splitlines()]
        need(len(attributes) == 48, 'All actual current-color query receipts')
        mesa = sys.platform.startswith('linux') and attributes[0]['driver']['vendor'] == 'Mesa'
        if mesa:
            command = [sys.executable, '-B', str(REFERENCE / 'mesa/compare.py'),
                       '--native-stdout', str(output / 'native.ndjson'),
                       '--attributes', str(attribute_path), '--allow-noble-replay',
                       '--output', str(output / 'mesa-comparison.json')]
        else:
            command = [sys.executable, '-B', str(REFERENCE / 'compare.py'),
                       '--native-stdout', str(output / 'native.ndjson'),
                       '--work-dir', str(output / 'comparison')]
        comparison = subprocess.run(command, capture_output=True, text=True, timeout=90, cwd=output)
        (output / 'comparison.stdout').write_text(comparison.stdout, newline='\n')
        (output / 'comparison.stderr').write_text(comparison.stderr, newline='\n')
        need(comparison.returncode == 0, 'Independent original/native Falling Sand comparison failed')
        if mesa:
            qualified = json.loads((output / 'mesa-comparison.json').read_text())
            need(qualified['status'] == 'PASS', 'Qualified Mesa state comparison')
            report['current_color_observation'] = qualified
            report['scope'] = qualified['scope']
        report['status'] = 'PASS'
    except BaseException as error:
        report['error'] = {'type': type(error).__name__, 'message': str(error)}
        raise
    finally:
        report['input_after_sha256'] = hashes(inputs)
        report['inputs_unchanged'] = before == report['input_after_sha256']
        if not report['inputs_unchanged']:
            report['status'] = 'FAIL'
        (output / 'report.json').write_text(json.dumps(report, indent=2) + '\n', newline='\n')
        print(f'Falling Sand validation: {report["status"]}; {output / "report.json"}')
    need(report['status'] == 'PASS', 'Unchanged native execution inputs')


if __name__ == '__main__':
    main()
