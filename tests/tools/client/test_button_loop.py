"""Exercise a Stone Button and adjacent redstone dust in the saved wall circuit."""

import argparse
import gzip
import os
from pathlib import Path
import subprocess
import tempfile

import test_lever_loop as circuit


def run(executable, assets, artifacts):
    modules = circuit.modules()
    world, torch, parser = (modules[name] for name in ('world', 'torch', 'parser'))
    artifacts.mkdir(parents=True, exist_ok=True)
    evidence = Path(tempfile.mkdtemp(prefix='button-circuit-', dir=artifacts))
    for name in ('entries', 'snapshots'):
        (evidence / name).mkdir()
    with tempfile.TemporaryDirectory(prefix='home-', dir=evidence) as tmp:
        game = Path(tmp) / '.minecraft'
        world.repeat_statistics(game, assets)
        (game / 'options.txt').write_bytes(b'viewDistance:3\ndifficulty:2\n')
        saves = game / 'saves'
        for folder, title, played in (('older', 'Old world', 1303000000000),
                                      ('bravo', '', 1304000000000),
                                      ('alpha', 'Button world', 1304000000000)):
            directory = saves / folder
            directory.mkdir(parents=True)
            wire = (torch.metadata(world, title, played, 77) if folder == 'alpha'
                    else world.metadata(title, played, 19132))
            (directory / 'level.dat').write_bytes(gzip.compress(wire, mtime=0))
            (directory / 'preserve-chunk.dat').write_bytes(b'authored unrelated bytes')
        region = saves / 'alpha' / 'region'
        region.mkdir()
        circuit.authored_regions(modules, region)
        env = dict(os.environ, APPDATA=tmp, LOCALAPPDATA=tmp, HOME=tmp, USERPROFILE=tmp,
                   ALSOFT_DRIVERS='null', MC_WORLD_RELOAD_SAVES=str(saves),
                   MC_WORLD_SAVE_TITLE_SAVES=str(saves),
                   MC_WORLD_SAVE_TITLE_SNAPSHOTS=str(evidence / 'snapshots'),
                   MC_WORLD_SAVE_TITLE_ENTRIES=str(evidence / 'entries'))
        output = evidence / 'client.log'
        print(f'Client output: {output}', flush=True)
        with output.open('w', encoding='utf-8') as log:
            result = subprocess.run([executable, assets, 'button-circuit', evidence],
                                    stdout=log, stderr=subprocess.STDOUT, env=env, timeout=240)
        lines = output.read_text(encoding='utf-8').splitlines()
        if result.returncode != 0:
            raise RuntimeError('\n'.join(lines[-20:]))
        circuit.require('BUTTON_GUI_RETURN placement=1 right-pulse=1 left-pulse=1 reloaded=1' in lines
                        and any(line.startswith('LEVER_GUI_FINISH cleanup=1 windows-absent=1')
                                for line in lines), 'completed Button input, reload and window cleanup')
        data = parser.Nbt(gzip.decompress((saves / 'alpha' / 'level.dat').read_bytes())).root()
        torch.inventory(data['Data'][1]['Player'][1], 77, 1)
        chunk = modules['farming'].selected_chunk(parser, region / 'r.0.0.mcr')[4]
        items, chunks = modules['mining'].saved_items(parser, saves / 'alpha')
        circuit.require(chunks == 441 and not items, '441 saved Chunks and no dropped Items')
        for x, y, z, block, meta in ((3, 65, 2, 77, 4), (3, 65, 3, 1, 0), (4, 65, 2, 55, 0)):
            index = (x << 11) | (z << 7) | y
            circuit.require(chunk['Blocks'][1][index] == block and
                            circuit.nibble(chunk['Data'][1], index) == meta, 'saved Button circuit')
    print('Passed Button placement, two pulses, save and reselection')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('executable', 'assets', 'artifacts'):
        parser.add_argument('--' + name, type=Path, required=True)
    args = parser.parse_args()
    run(args.executable.resolve(strict=True), args.assets.resolve(strict=True),
        args.artifacts.resolve())
