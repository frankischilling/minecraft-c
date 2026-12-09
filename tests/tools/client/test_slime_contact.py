"""Three authored saved-Slime scenes through ordinary graphical single-player.

Size1 nearby and size2 distant preserve Player20; size2 nearby damages Player
20->18. Real Timer/World/nearby scan, returned World/HUD, SDK pause/save and
independent Player/NPC NBT and damage-statistic readback. No direct hurt/tick,
source-state repair, normalized Random or original whole-frame parity claim.
"""
import argparse
import gzip
import hashlib
import json
import math
import os
from pathlib import Path
import re
import struct
import sys
import tempfile
import time
import zlib

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_bed_placement as bed
import test_bed_sleep as night
import test_zombie_damage as zombie
import test_arrow_slime as arrow

require = bed.require
PROFILES = {'harmless': dict(size=1, dx=.5, health=20),
            'harmful': dict(size=2, dx=.5, health=18),
            'distant': dict(size=2, dx=1.5, health=20)}


def slime_payload(world, profile):
    p = PROFILES[profile]
    y = 64. + struct.unpack('>f', struct.pack('>f', 1.62))[0]
    raw = arrow.base_entity(world, 'Slime', (.5 + p['dx'], y, .5), (0., 0., 0.), 0)
    for key, value in (('Health', p['size'] ** 2), ('HurtTime', 0), ('DeathTime', 0), ('AttackTime', 0)):
        raw += world.tag(2, key, struct.pack('>h', value))
    return raw + world.tag(3, 'Size', struct.pack('>i', p['size'] - 1)) + b'\0'


def author_regions(world, helper, directory, profile):
    bed.author_regions(world, directory, lambda x, z: night.glowstone_arrays())
    path = directory / 'r.0.0.mcr'
    original = path.read_bytes()
    image = bytearray(8192)
    for slot, location in enumerate(struct.unpack_from('>1024I', original)):
        if location == 0:
            continue
        offset = (location >> 8) * 4096
        length = struct.unpack_from('>I', original, offset)[0]
        body = original[offset:offset + length + 4]
        if slot == 0:
            raw = helper.record_raw({'body': body})
            empty = world.tag(9, 'Entities', b'\x0a' + bytes(4))
            require(raw.count(empty) == 1, 'One authored empty source Entity list')
            raw = raw.replace(empty, world.tag(9, 'Entities', b'\x0a' + struct.pack('>i', 1) +
                                               slime_payload(world, profile)))
            compressed = b'\2' + zlib.compress(raw)
            body = struct.pack('>I', len(compressed)) + compressed
        count = (len(body) + 4095) // 4096
        struct.pack_into('>I', image, slot * 4, ((len(image) // 4096) << 8) | count)
        image.extend(body + bytes(count * 4096 - len(body)))
    path.write_bytes(image)


def input_check(nbt, helper, level_path, directory, profile):
    p = PROFILES[profile]
    data = nbt.inflate(nbt.read(level_path), 31)['Data'][1]
    player = data['Player'][1]
    zombie.player_fields(player, 20, inventory_type=10)
    y = 64. + struct.unpack('>f', struct.pack('>f', 1.62))[0]
    require(data['Time'] == [4, 13000] and player['OnGround'] == [1, 1] and
            player['Pos'] == [9, [6, zombie.bits((.5, y, .5), 'd')]] and
            player['Motion'] == [9, [6, [0, 0, 0]]] and player['Rotation'] == [9, [5, [0, 0]]],
            'Exact pre-bootstrap awake unarmored Player20 and geometry')
    expected = night.glowstone_arrays()
    records = helper.region_records(directory)
    require(set(records) == {(x, z) for x in range(-8, 9) for z in range(-8, 9)},
            '289 complete authored stored Chunks')
    actors = []
    for (x, z), record in records.items():
        level = nbt.Nbt(helper.record_raw(record)).root()['Level'][1]
        require(level['xPos'] == [3, x] and level['zPos'] == [3, z] and
                level['TerrainPopulated'] == [1, 1] and level['TileEntities'] == [9, [10, []]] and
                all(level[name] == [7, value] for name, value in expected.items()) and
                level['Entities'][0] == 9 and level['Entities'][1][0] == 10,
                'Exact stored lit planes and typed Entity lists')
        actors.extend((x, z, entity) for entity in level['Entities'][1][1])
    require(len(actors) == 1 and actors[0][:2] == (0, 0), 'One saved Slime in authored Chunk0,0')
    actor = actors[0][2]
    expected_actor = {'id': [8, 'Slime'],
                      'Pos': [9, [6, zombie.bits((.5 + p['dx'], y, .5), 'd')]],
                      'Motion': [9, [6, [0, 0, 0]]], 'Rotation': [9, [5, [0, 0]]],
                      'FallDistance': [5, 0], 'Fire': [2, 0], 'Air': [2, 300],
                      'OnGround': [1, 0], 'Health': [2, p['size'] ** 2],
                      'HurtTime': [2, 0], 'DeathTime': [2, 0], 'AttackTime': [2, 0],
                      'Size': [3, p['size'] - 1]}
    require(actor == expected_actor,
            'Exact canonical saved Slime size/health/pose, zero motion/timers; no target or Random edits')
    # Both side lengths intersect the real GS pickup box expanded by1 in X/Z.
    require(p['dx'] - .3 * p['size'] < 1.3 and
            y < 64. + struct.unpack('>f', struct.pack('>f', 1.8))[0] and
            (p['dx'] < .6 * p['size']) == (profile != 'distant'),
            'Authored nearby pickup geometry and strict UW distance arm')
    return dict(profile=profile, chunks=289, time=13000, difficulty=2, slimes=1,
                size=p['size'], player_health=20, expected_health=p['health'],
                player_position=[.5, y, .5], slime_position=[.5 + p['dx'], y, .5],
                normalized_random=False, armor=0, inventory=[],
                plane_sha256={name: hashlib.sha256(value).hexdigest() for name, value in expected.items()})


def receipts(stdout, monitor, profile):
    p = PROFILES[profile]
    lines = stdout.splitlines()
    bounds = ','.join(map(str, monitor['selected']['work']))
    for window in ('frame', 'canvas'):
        selected = [line for line in lines if line.startswith('SLIME_CONTACT_MONITOR window=' + window + ' ')]
        require(len(selected) == 1 and selected[0].endswith(' target=' + bounds),
                'Both actual native source windows on physical monitor2')
    exact = (
        f"SLIME_CONTACT_INPUTS profile={profile} chunks=289 glowstone-y=63 saved-Slime=1 difficulty=2 player-health=20 size={p['size']} armor=0 pre-bootstrap-only=1",
        f"SLIME_CONTACT_LOAD profile={profile} saved-NBT=1 canonical=uw size={p['size']} same-world-and-classes=1 single-target=1",
        'SLIME_CONTACT_SAVE button-id=1 source-leave=366 saved-Player=1 saved-Slime=1 new-title=1')
    require(all(lines.count(line) == 1 for line in exact) and
            [lines.index(line) for line in exact] == sorted(lines.index(line) for line in exact),
            'Ordered actual saved actor/load/save return receipts')
    geometry = [line for line in lines if line.startswith('SLIME_CONTACT_GEOMETRY ')]
    g = re.fullmatch(rf'SLIME_CONTACT_GEOMETRY profile={profile} actor=([0-9a-f]+) player=([0-9a-f]+) '
                     rf'size={p["size"]} nearby=1 distance=(\S+) distance-eligible-seen=([01]) '
                     r'actor-position=(\S+) player-position=(\S+) actor-box=(\S+) player-box=(\S+)', geometry[0]) if len(geometry) == 1 else None
    require(g is not None and int(g[1], 16) != 0 and int(g[2], 16) != 0 and g[1] != g[2],
            'Actual distinct target/Player identities and observed nearby scan geometry')
    distance = float.fromhex(g[3])
    positions = [[float.fromhex(word) for word in g[index].split(',')] for index in (5, 6)]
    boxes = [[float.fromhex(word) for word in g[index].split(',')] for index in (7, 8)]
    require(all(len(row) == 6 and all(math.isfinite(v) for v in row) for row in boxes),
            'Finite actual target/Player bounds')
    a, b = boxes
    require(all(a[i] < a[i + 3] and b[i] < b[i + 3] for i in range(3)) and
            a[3] > b[0] - 1 and a[0] < b[3] + 1 and a[4] > b[1] and a[1] < b[4] and
            a[5] > b[2] - 1 and a[2] < b[5] + 1,
            'Actual distinct boxes intersect GS nearby scan expanded by1,0,1')
    require(math.isfinite(distance) and all(len(row) == 3 and all(math.isfinite(v) for v in row)
                                          for row in positions) and
            distance >= 0 and (profile != 'harmful' or g[4] == '1') and
            (profile != 'distant' or (g[4] == '0' and distance >= 1.2)),
            'Source-sized contact distance eligibility observed without invoking source')
    frames = [line for line in lines if line.startswith('SLIME_CONTACT_FRAME ')]
    frame = re.fullmatch(rf'SLIME_CONTACT_FRAME profile={profile} health-before=20 health={p["health"]} '
                         r'statistic2021=([0-9]+) actor-ticks=([0-9]+) resistance=([0-9]+) '
                         r'previous-health=([0-9]+) max-hurt=([0-9]+) terrain=1 HUD=1 empty-slots=9 '
                         r'source-px=1013 source-uq=2101', frames[0]) if len(frames) == 1 else None
    require(frame is not None and int(frame[2]) >= 3, 'Real returned tick/terrain/HUD outcome')
    statistic = int(frame[1])
    require((profile == 'harmful' and statistic >= 2 and statistic % 2 == 0 and
             0 < int(frame[3]) <= 20 and frame.group(4, 5) == ('20', '10')) or
            (profile != 'harmful' and statistic == 0), 'Actual health/statistic/resistance result')
    pauses = [line for line in lines if line.startswith('SLIME_CONTACT_PAUSE ')]
    pause = re.fullmatch(rf'SLIME_CONTACT_PAUSE profile={profile} escape-sdk=1 source-pause=1 keyboard-drained=1 '
                         rf'simulation-paused=1 health={p["health"]} statistic2021=([0-9]+)',
                         pauses[0]) if len(pauses) == 1 else None
    require(pause is not None, 'Real SDK Escape/paused exact Health')
    paused_statistic = int(pause[1])
    require((profile == 'harmful' and paused_statistic >= statistic and paused_statistic % 2 == 0) or
            (profile != 'harmful' and paused_statistic == 0), 'Unrepaired actual paused damage statistic')
    footer = [line for line in lines if line.startswith('SLIME_CONTACT_FINISH ')]
    require(len(footer) == 1 and re.fullmatch(
        r'SLIME_CONTACT_FINISH cleanup=1 windows-absent=1 checks=[1-9][0-9]*', footer[0]),
        'Checked terminal cleanup')
    require(not any('FAILURE' in line for line in lines), 'Failed source/focus opportunity never qualifies')
    return dict(profile=profile, health=[20, p['health']], statistic=paused_statistic,
                source_nearby_geometry=True, raw_distance=g[3], SDK_pause_save=True, cleanup=True)


def statistics_readback(game, assets, expected):
    mapping = dict(line.split(',', 1) for line in (assets / 'jar/achievement/map.txt').read_text(encoding='ascii').splitlines()
                   if ',' in line)
    matches = []
    for path in sorted((game / 'stats').glob('*.dat')):
        require(path.stat().st_size <= 1048576, 'Bounded saved statistics input')
        value = json.loads(path.read_text(encoding='ascii'))
        require(type(value) is dict and type(value.get('stats-change')) is list, 'Source statistics shape')
        entries, payload = {}, ''
        for row in value['stats-change']:
            require(type(row) is dict and len(row) == 1, 'One actual statistic per entry')
            key, count = next(iter(row.items()))
            require(key not in entries and key in mapping and type(count) is int, 'Known unique actual statistic')
            entries[key] = count
            payload += mapping[key] + ',' + str(count) + ','
        salt = value.get('user', {}).get('sessionid', 'local')
        checksum = format(int.from_bytes(hashlib.md5((salt + payload).encode('ascii')).digest(), 'big'), 'x')
        require(value.get('checksum') == checksum, 'Independent statistics checksum')
        if '2021' in entries:
            require(entries['2021'] == expected, 'Saved damage statistic equals actual paused value')
            matches.append(dict(file=path.name, value=expected, sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
    require(expected == 0 or matches, 'Accepted damage has a saved damage statistic')
    return matches


def saved_slime(entities, paused):
    require(type(paused) is dict and paused.get('id') == [8, 'Slime'],
            'Complete canonical paused target Slime record')
    matches = [entity for entity in entities if zombie.same_tagged_value(entity, paused)]
    require(len(matches) == 1, 'Exactly one complete paused target Slime matches the committed records')
    return matches[0]


def readback(nbt, helper, saves, evidence, profile):
    p = PROFILES[profile]
    player = nbt.Nbt(nbt.read(evidence / 'slime-player-paused.nbt')).root()
    actor = nbt.Nbt(nbt.read(evidence / 'slime-npc-paused.nbt')).root()
    zombie.player_fields(player, p['health'])
    data = nbt.inflate(nbt.read(saves / 'alpha/level.dat'), 31)['Data'][1]
    saved_player = data['Player'][1]
    zombie.player_fields(saved_player, p['health'])
    require(13000 <= data['Time'][1] < 24000, 'Ordinary elapsed World time')
    for name in ('Pos', 'Motion', 'Rotation', 'Health', 'Inventory', 'Dimension', 'Score',
                 'Sleeping', 'SleepTimer', 'HurtTime', 'DeathTime', 'AttackTime'):
        require(player[name] == saved_player[name], 'Paused Player matches real ordinary save: ' + name)
    require(actor['id'] == [8, 'Slime'] and actor['Size'] == [3, p['size'] - 1] and
            actor['Health'] == [2, p['size'] ** 2] and actor['DeathTime'] == [2, 0],
            'Canonical live target Slime and actual Size/Health')
    entities, chunks = [], []
    for coordinate, record in helper.region_records(saves / 'alpha/region').items():
        raw = helper.record_raw(record)
        level = nbt.Nbt(raw).root()['Level'][1]
        entities.extend(level['Entities'][1][1])
        chunks.append(dict(coordinate=list(coordinate), sha256=hashlib.sha256(raw).hexdigest()))
    target = saved_slime(entities, actor)
    return dict(time=data['Time'][1], health=p['health'], size=p['size'],
                matching_target_slimes=1, paused_Player_and_Slime_match_save=True,
                saved_entities=len(entities),
                additional_entities=[entity for entity in entities if entity is not target],
                chunks=chunks)


def self_test():
    world, nbt, helper = bed.modules()
    refused = 0
    with tempfile.TemporaryDirectory(prefix='slime-contact-inputs-') as name:
        root = Path(name)
        for profile in PROFILES:
            scene = root / profile
            scene.mkdir()
            region = scene / 'region'
            region.mkdir()
            level = scene / 'level.dat'
            raw = zombie.metadata(world, 'Slime contact', 1304000000000)
            level.write_bytes(gzip.compress(raw, mtime=0))
            author_regions(world, helper, region, profile)
            checked = input_check(nbt, helper, level, region, profile)
            require(checked['slimes'] == 1 and checked['size'] == PROFILES[profile]['size'],
                    'Independently decoded complete authored profile')
            for old, new in ((world.tag(2, 'Health', struct.pack('>h', 20)),
                              world.tag(2, 'Health', struct.pack('>h', 18))),
                             (world.tag(4, 'Time', struct.pack('>q', 13000)),
                              world.tag(4, 'Time', bytes(8)))):
                level.write_bytes(gzip.compress(raw.replace(old, new), mtime=0))
                try:
                    input_check(nbt, helper, level, region, profile)
                except ValueError:
                    refused += 1
                else:
                    raise ValueError('Corrupt initial Player/World state accepted')
            level.write_bytes(gzip.compress(raw, mtime=0))
            outer = region / 'r.-1.-1.mcr'
            complete = outer.read_bytes()
            missing = bytearray(complete)
            struct.pack_into('>I', missing, ((-8 & 31) + (-8 & 31) * 32) * 4, 0)
            outer.write_bytes(missing)
            try:
                input_check(nbt, helper, level, region, profile)
            except ValueError:
                refused += 1
            else:
                raise ValueError('Missing authored Chunk accepted')
            outer.write_bytes(complete)
    paused = {'id': [8, 'Slime'], 'Size': [3, 1], 'Health': [2, 4],
              'Pos': [9, [6, [1, 2, 3]]], 'HurtTime': [2, 0]}
    unrelated = {'id': [8, 'Chicken'], 'Health': [2, 4]}
    require(saved_slime([unrelated, dict(paused)], paused) == paused,
            'One complete target survives separately saved fringe NPCs')
    for entities in ([], [unrelated], [dict(paused), dict(paused)],
                     [dict(paused, Size=[3, 0])], [dict(paused, Health=[2, 3])],
                     [dict(paused, HurtTime=[2, False])]):
        try:
            saved_slime(entities, paused)
        except ValueError:
            refused += 1
        else:
            raise ValueError('Missing, duplicate or changed saved target Slime accepted')
    monitor = dict(selected=dict(work=[100, 200, 1920, 1080]))
    for profile, p in PROFILES.items():
        harmful = profile == 'harmful'
        statistic = 4 if harmful else 0
        distance = 1.5 if profile == 'distant' else .5
        good = '\n'.join((
            'SLIME_CONTACT_MONITOR window=frame x=110 y=210 width=854 height=480 target=100,200,1920,1080',
            'SLIME_CONTACT_MONITOR window=canvas x=110 y=210 width=854 height=480 target=100,200,1920,1080',
            f"SLIME_CONTACT_INPUTS profile={profile} chunks=289 glowstone-y=63 saved-Slime=1 difficulty=2 player-health=20 size={p['size']} armor=0 pre-bootstrap-only=1",
            f"SLIME_CONTACT_LOAD profile={profile} saved-NBT=1 canonical=uw size={p['size']} same-world-and-classes=1 single-target=1",
            f"SLIME_CONTACT_GEOMETRY profile={profile} actor=10 player=20 size={p['size']} nearby=1 distance={distance.hex()} distance-eligible-seen={int(harmful or profile == 'harmless')} actor-position=0x1p+0,0x1.068p+6,0x1p-1 player-position=0x1p-1,0x1.068p+6,0x1p-1 actor-box=0x1p-2,0x1.068p+6,0x0p+0,0x1p+1,0x1.0bp+6,0x1p+0 player-box=0x1p-3,0x1p+6,0x1p-3,0x1p+0,0x1.073p+6,0x1p+0",
            f"SLIME_CONTACT_FRAME profile={profile} health-before=20 health={p['health']} statistic2021={statistic} actor-ticks=4 resistance={16 if harmful else 0} previous-health={20 if harmful else 0} max-hurt={10 if harmful else 0} terrain=1 HUD=1 empty-slots=9 source-px=1013 source-uq=2101",
            f"SLIME_CONTACT_PAUSE profile={profile} escape-sdk=1 source-pause=1 keyboard-drained=1 simulation-paused=1 health={p['health']} statistic2021={statistic}",
            'SLIME_CONTACT_SAVE button-id=1 source-leave=366 saved-Player=1 saved-Slime=1 new-title=1',
            'SLIME_CONTACT_FINISH cleanup=1 windows-absent=1 checks=100')) + '\n'
        require(receipts(good, monitor, profile)['health'][1] == p['health'], 'Finite complete receipt control')
        for bad in (good.replace(f"health={p['health']}", 'health=0'),
                    good.replace('nearby=1', 'nearby=0'),
                    good.replace('source-uq=2101', 'source-uq=0'),
                    good.replace('SLIME_CONTACT_FINISH', 'INCOMPLETE'),
                    good + next(line for line in good.splitlines() if line.startswith('SLIME_CONTACT_FRAME ')) + '\n',
                    good + 'SLIME_CONTACT_FAILURE retained=1\n'):
            try:
                receipts(bad, monitor, profile)
            except ValueError:
                refused += 1
            else:
                raise ValueError('Corrupt native outcome accepted')
        if harmful:
            for bad in (good.replace('statistic2021=4', 'statistic2021=0'),
                        good.replace('resistance=16', 'resistance=0'),
                        good.replace('distance-eligible-seen=1', 'distance-eligible-seen=0')):
                try:
                    receipts(bad, monitor, profile)
                except ValueError:
                    refused += 1
                else:
                    raise ValueError('Missing real damage evidence accepted')
    print(f'Slime contact inputs:3 single-target saved scenes,289 lit Chunks each; {refused} corrupt input/receipt controls rejected; no native process')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--executable', type=Path)
    parser.add_argument('--assets', type=Path)
    parser.add_argument('--work-dir', type=Path)
    parser.add_argument('--self-test', action='store_true')
    parser.add_argument('--profile', action='append', choices=tuple(PROFILES))
    args = parser.parse_args()
    if args.self_test:
        self_test(); return
    require(os.name == 'nt' and args.executable and args.assets and args.work_dir,
            'Windows scene requires executable/assets/work-dir')
    monitor = night.second_monitor()
    for profile in args.profile or PROFILES:
        run_scene(args, monitor, profile)


def run_scene(args, monitor, profile):
    world, nbt, helper = bed.modules()
    executable, assets = args.executable.resolve(strict=True), args.assets.resolve(strict=True)
    args.work_dir.mkdir(parents=True, exist_ok=True)
    evidence = Path(tempfile.mkdtemp(prefix='slime-contact-' + profile + '-', dir=args.work_dir.resolve()))
    appdata = evidence / 'appdata'; game = appdata / '.minecraft'
    world.repeat_statistics(game, assets)
    (game / 'options.txt').write_bytes(b'viewDistance:3\ndifficulty:2\n')
    saves = game / 'saves'; saves.mkdir()
    for folder, display, played in (('older', 'Old world', 1303000000000), ('bravo', '', 1304000000000),
                                    ('alpha', 'Slime contact', 1304000000000)):
        directory = saves / folder; directory.mkdir()
        raw = zombie.metadata(world, display, played) if folder == 'alpha' else world.metadata(display, played, 19132)
        (directory / 'level.dat').write_bytes(gzip.compress(raw, mtime=0))
        (directory / 'preserve-chunk.dat').write_bytes(b'authored unrelated Slime scene bytes\0\xff')
    region = saves / 'alpha/region'; region.mkdir()
    author_regions(world, helper, region, profile)
    inputs = input_check(nbt, helper, saves / 'alpha/level.dat', region, profile)
    before_files = world.save_title_files(saves, evidence / 'before')
    source, resources = bed.fingerprints(bed.input_paths(executable)), world.snapshot(assets)
    environment = os.environ.copy()
    environment.update(APPDATA=str(appdata), LOCALAPPDATA=str(appdata), USERPROFILE=str(appdata),
                       HOME=str(appdata), ALSOFT_DRIVERS='null',
                       SDL_DISPLAY_USABLE_BOUNDS=','.join(map(str, monitor['selected']['work'])))
    report = dict(status='FAIL', scope=__doc__, inputs=inputs, monitor=monitor,
                  source_product_before=source, assets_before=resources)
    try:
        result = world.retained_native_run([str(executable), str(assets), profile, str(evidence)],
            environment, evidence, saves, before_files, 'slime-contact-' + profile, time.time_ns() // 1000000,
            bed.NATIVE_SECONDS)
        print(result.stdout, end=''); print(result.stderr, end='', file=sys.stderr)
        require(result.returncode == 0 and result.stderr == '', 'Actual native Slime contact scene failed; retain this opportunity')
        report['native'] = receipts(result.stdout, monitor, profile)
        report['readback'] = readback(nbt, helper, saves, evidence, profile)
        report['statistics'] = statistics_readback(game, assets, report['native']['statistic'])
        after = world.save_title_files(saves, evidence / 'after-verified')
        require(all(after.get(name) == value for name, value in before_files.items()
                    if not name.startswith('alpha/') or name.endswith('/preserve-chunk.dat')),
                'Unrelated Worlds and files preserved')
        report['screenshots'] = {}
        for phase in ('contact', 'paused', 'title'):
            path = evidence / ('slime-' + phase + '.png'); data = path.read_bytes()
            require(data.startswith(b'\x89PNG\r\n\x1a\n') and struct.unpack('>II', data[16:24]) == (854, 480),
                    'Actual854x480 source scene frame: ' + phase)
            report['screenshots'][path.name] = hashlib.sha256(data).hexdigest()
        report['status'] = 'PASS'
    except BaseException as error:
        report['error'] = dict(type=type(error).__name__, message=str(error)); raise
    finally:
        report['source_product_after'] = bed.fingerprints(bed.input_paths(executable))
        report['assets_after'] = world.snapshot(assets)
        unchanged = source == report['source_product_after'] and resources == report['assets_after']
        if not unchanged:
            report['status'] = 'FAIL'
        (evidence / 'report.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
        require(unchanged, 'Source/product/imported resources changed during native opportunity')
    print('Loaded Slime contact ' + profile + ':PASS; ' + str(evidence / 'report.json'))


if __name__ == '__main__':
    main()
