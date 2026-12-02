"""Export selected observations from a completed four-VM private capture."""
import argparse
import json
from pathlib import Path
import shutil
import sys

sys.dont_write_bytecode = True
import packet as P


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--capture', type=Path, required=True)
    args = parser.parse_args()
    source = args.capture.resolve(strict=True)
    P.need(source.is_relative_to((P.ROOT / '.local').resolve()), 'Isolated capture inside private source copy')
    report = P.load(source / 'capture.json')
    P.need(report['status'] == 'PASS' and report['profiles'] == P.PROFILE_COUNT and report['calls_per_vm'] == P.CALL_COUNT and
           report['input_before_sha256'] == report['input_after_sha256'] and
           report['helper_before_sha256'] == report['helper_after_sha256'], 'Qualified unchanged original capture')
    data, pins = P.load(source / 'finite.json'), P.load(source / 'source-pins.json')
    P.need(data['producer_sha256'] == {name: P.digest(P.HERE / name) for name in P.SOURCES} and
           data['source_pins_sha256'] == P.digest(source / 'source-pins.json') and
           pins['archive']['sha256'] == P.JAR, 'Captured producer/archive pins')
    def process(value):
        P.need(type(value['exit']) is int and value['exit'] == 0 and value['timed_out'] is False and
               value['output_overflow'] is False and value['pipe_capture_complete'] is True and
               value['reader_errors'] == {}, 'Bounded successful target process')
        stdout, stderr = source / value['stdout_file'], source / value['stderr_file']
        P.need(P.digest(stdout) == value['stdout_sha256'] and P.digest(stderr) == value['stderr_sha256'], 'Retained raw process streams')
        return {k: value[k] for k in ('exit', 'timed_out', 'output_overflow', 'pipe_capture_complete',
                                      'reader_errors', 'stdout_sha256', 'stderr_sha256')}
    ordinary, debugger = [process(r) for r in report['ordinary']], [process(r) for r in report['debugger']]
    aliases = {}
    for key in report['input_before_sha256']:
        path = Path(key)
        if path == P.ROOT or path.is_relative_to(P.ROOT): name = 'checkout/' + path.relative_to(P.ROOT).as_posix()
        elif path.name in ('java.exe', 'javac.exe', 'java', 'javac'): name = 'jdk/' + path.name
        else: name = 'original/' + path.name
        P.need(name not in aliases, 'Unique public input identities'); aliases[name] = report['input_before_sha256'][key]
    receipt = {'schema': 'FALLING_TICK_CAPTURE_RECEIPT_V1', 'status': 'PASS', 'profiles': P.PROFILE_COUNT,
               'calls_per_vm': P.CALL_COUNT, 'roles': report['roles'], 'ordinary': ordinary, 'debugger': debugger,
               'input_before_sha256': aliases, 'input_after_sha256': dict(aliases),
               'helper_before_sha256': report['helper_before_sha256'], 'helper_after_sha256': report['helper_after_sha256'],
               'finite_sha256': P.digest(source / 'finite.json'), 'source_pins_sha256': P.digest(source / 'source-pins.json')}
    P.receipt(receipt)
    for name in ('finite.json', 'source-pins.json'): shutil.copyfile(source / name, P.HERE / name)
    (P.HERE / 'capture-receipt.json').write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8', newline='\n')
    P.finite()
    print('Falling Sand original export: 23 profiles; 30 calls; four fresh VMs')


if __name__ == '__main__':
    main()
