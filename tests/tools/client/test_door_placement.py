"""Normal held Wooden/Iron Door placement and refused upper-cell placement.

Wood includes actual picked SDK open/close taps, ordinary save/reselection and a
new click on the restored Door. All scenes use returned terrain, HUD and SDK
Save and Quit; independent NBT checks both cells and Player inventory.
"""
import argparse
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import sys
import tempfile
import time

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_bed_placement as bed
import display_scene
import test_zombie_damage as zombie

require = bed.require
PROFILES = {'wood': (324,64,0,-10.), 'iron': (330,71,0,0.), 'refused': (324,64,1,0.)}


def metadata(world, display, played, profile):
    item, _, _, yaw = PROFILES[profile]
    raw = bed.metadata(world, display, played)
    old = world.tag(2, 'id', struct.pack('>h', 355)) + world.tag(1, 'Count', b'\2')
    new = world.tag(2, 'id', struct.pack('>h', item)) + world.tag(1, 'Count', b'\1')
    rotation = world.tag(9, 'Rotation', b'\5' + struct.pack('>i2f', 2, 0., 41.))
    require(raw.count(old) == raw.count(rotation) == 1, 'One authored held stack and camera')
    return raw.replace(old, new).replace(rotation, world.tag(9, 'Rotation', b'\5' + struct.pack('>i2f', 2, yaw, 41.)))


def inventory(player, item, count):
    require(player.get('Health') == [2, 20] and player.get('Dimension') == [3, 0] and
            player.get('Sleeping') == [1, 0] and player.get('SleepTimer') == [2, 0], 'Healthy awake Player')
    stacks = [] if not count else [{'Slot': [1, 0], 'id': [2, item], 'Count': [1, count], 'Damage': [2, 0]}]
    # The ordinary source NBT writer serializes an empty List with Byte type1
    # (storage/nbt/nbt.c), while nonempty Inventory entries are Compounds10.
    require(player.get('Inventory') == [9, [10 if count else 1, stacks]],
            'Exact independent Door inventory and consumed-slot clearing')


def arrays_for(profile, x, z):
    arrays = bed.grass_arrays()
    if profile == 'refused' and x == z == 0:
        blocks = bytearray(arrays['Blocks']); blocks[(2 << 7) | 65] = 1
        arrays['Blocks'] = bytes(blocks)
        sky = bytearray(arrays['SkyLight'])
        for y in (64, 65):
            index = (2 << 7) | y
            sky[index >> 1] &= ~(15 << ((index & 1) * 4))
        arrays['SkyLight'] = bytes(sky)
        heights = bytearray(arrays['HeightMap']); heights[2 << 4] = 66
        arrays['HeightMap'] = bytes(heights)
    return arrays


def author_regions(world, directory, profile):
    bed.author_regions(world, directory, lambda x,z: arrays_for(profile,x,z))


def input_check(nbt, helper, level_path, directory, profile):
    item, block, refused, yaw = PROFILES[profile]
    data = nbt.inflate(nbt.read(level_path), 31)['Data'][1]; player = data['Player'][1]
    inventory(player,item,1)
    y = 64. + struct.unpack('>f', struct.pack('>f', 1.62))[0]
    require(data['Time'] == [4,0] and player['OnGround'] == [1,1] and
            player['Pos'] == [9,[6,zombie.bits((.5,y,.5),'d')]] and
            player['Motion'] == [9,[6,[0,0,0]]] and
            player['Rotation'] == [9,[5,zombie.bits((yaw,41.),'f')]], 'Exact pre-bootstrap grounded Player and eligible floor camera')
    records = helper.region_records(directory)
    require(set(records) == {(x,z) for x in range(-8,9) for z in range(-8,9)}, '289 declared complete Chunks')
    for (x,z), record in records.items():
        level = nbt.Nbt(helper.record_raw(record)).root()['Level'][1]
        require(level['xPos'] == [3,x] and level['zPos'] == [3,z] and level['TerrainPopulated'] == [1,1] and
                level['Entities'] == [9,[10,[]]] and level['TileEntities'] == [9,[10,[]]] and
                all(level[name] == [7,value] for name,value in arrays_for(profile,x,z).items()), 'Exact Grass63, lower Air64, authored upper cell, no Door/Entities')
    return dict(profile=profile,chunks=289,item=item,block=block,count=1,refused=bool(refused),
                lower=[0,64,2,0,0],upper=[0,65,2,refused,0],position=[.5,y,.5],yaw=yaw,pitch=41)


def receipts(stdout, monitor, profile):
    item,block,refused,yaw = PROFILES[profile]; placed = 1-refused; count=refused
    lines=stdout.splitlines(); bounds=','.join(map(str,monitor['selected']['work']))
    for window in ('frame','canvas'):
        rows=[s for s in lines if s.startswith('DOOR_PLACEMENT_MONITOR window='+window+' ')]
        require(len(rows)==1 and rows[0].endswith(' target='+bounds), 'Actual windows on selected monitor')
    expected=[f'DOOR_PLACEMENT_LOAD profile={profile} item={item} count=1 block={block} lower-air=1 upper={refused} selected=0 feet=64 yaw={int(yaw)} pitch=41 pre-bootstrap-only=1',
        'DOOR_PLACEMENT_FRAME phase=before source-px=1013 terrain=1 HUD=1 health=20 selected=0 item-slots=1 lower=0 upper=0',
        f'DOOR_PLACEMENT_INPUT phase=place SDK-right-tap=1 returned=1 block-uses=1 air-uses={refused} consumed={placed} used={placed} placed={placed} cleared={placed} HU-sounds=0 drained=1',
        f'DOOR_PLACEMENT_FRAME phase={"refused" if refused else "placed"} source-px=1013 terrain=1 HUD=1 health=20 selected=0 item-slots={count} lower={placed} upper={placed*9}']
    if profile=='wood':
        for phase,draw,lower,upper in (('open','opened',5,13),('close','closed',1,9)):
            expected.extend([f'DOOR_PLACEMENT_INPUT phase={phase} SDK-right-tap=1 returned=1 block-uses=1 air-uses=0 consumed=0 used=0 placed=0 cleared=0 HU-sounds=0 drained=1',
                f'DOOR_PLACEMENT_FRAME phase={draw} source-px=1013 terrain=1 HUD=1 health=20 selected=0 item-slots=0 lower={lower} upper={upper}'])
    expected.extend([f'DOOR_PLACEMENT_PAUSE profile={profile} escape-sdk=1 source-pause=1 keyboard-drained=1 simulation-paused=1 health=20 count={count}',
        f'DOOR_PLACEMENT_SAVE profile={profile} button-id=1 source-leave=366 saved-Player=1 saved-two-halves={placed} new-title=1'])
    if profile == 'wood':
        snapshots = []
        for phase in ('door-saved', 'door-resaved'):
            rows = [s for s in lines if s.startswith('WORLD_RELOAD_SNAPSHOT phase=' + phase + ' ')]
            require(len(rows) == 1 and re.fullmatch(r'WORLD_RELOAD_SNAPSHOT phase=' + phase +
                    r' files=[1-9][0-9]* bytes=[1-9][0-9]* actual-file-copy=1', rows[0]),
                    'Complete ordinary-save snapshot before/after reselect')
            snapshots.append(rows[0])
        expected.extend([snapshots[0],
            'DOOR_PLACEMENT_FRAME phase=reloaded source-px=1013 terrain=1 HUD=1 health=20 selected=0 item-slots=0 lower=1 upper=9',
            'DOOR_PLACEMENT_RELOAD folder=alpha SDK-reselect=1 distinct-load=1 distinct-world=1 distinct-player=1 distinct-handler=1 distinct-input=1 distinct-controller=1 saved-player-read=1 renderer-rebuilt=1 lower=64:1 upper=64:9 count=0 used=1',
            'DOOR_PLACEMENT_INPUT phase=reload-open SDK-right-tap=1 returned=1 block-uses=1 air-uses=0 consumed=0 used=0 placed=0 cleared=0 HU-sounds=0 drained=1',
            'DOOR_PLACEMENT_FRAME phase=reload-opened source-px=1013 terrain=1 HUD=1 health=20 selected=0 item-slots=0 lower=5 upper=13',
            'DOOR_PLACEMENT_RELOAD_PAUSE profile=wood escape-sdk=1 source-pause=1 keyboard-drained=1 simulation-paused=1 health=20 count=0',
            'DOOR_PLACEMENT_RELOAD_SAVE profile=wood button-id=1 source-leave=366 saved-Player=1 saved-two-halves=1 new-title=1',
            snapshots[1]])
    require(all(lines.count(s)==1 for s in expected) and [lines.index(s) for s in expected]==sorted(lines.index(s) for s in expected), 'Complete ordered SDK placement/activation/frame/pause/save route')
    footer=[s for s in lines if s.startswith('DOOR_PLACEMENT_FINISH ')]
    require(len(footer)==1 and re.fullmatch(r'DOOR_PLACEMENT_FINISH cleanup=1 windows-absent=1 checks=[1-9][0-9]*',footer[0]) and
            lines.index(footer[0]) > lines.index(expected[-1]), 'Checked cleanup after complete save/reload route')
    require(not any('FAILURE' in s for s in lines), 'Failed opportunities never qualify')
    require(len([s for s in lines if s.startswith('DOOR_PLACEMENT_INPUT ')])==(4 if profile=='wood' else 1), 'Exact click count')
    return dict(profile=profile,placed=bool(placed),count=count,wood_open_close=profile=='wood',
                ordinary_reselect=profile=='wood',restored_Door_operated=profile=='wood',SDK_save=True,cleanup=True)


def readback(nbt, helper, saves, evidence, profile):
    initial_saves = evidence / 'native-snapshots/door-saved' if profile == 'wood' else saves
    first = saved_readback(nbt, helper, initial_saves, evidence / 'door-player-paused.nbt', profile)
    if profile != 'wood':
        return first
    loaded = nbt.Nbt(nbt.read(evidence / 'door-player-reloaded.nbt')).root()
    initial_data = nbt.inflate(nbt.read(initial_saves / 'alpha/level.dat'), 31)['Data'][1]
    initial_player = initial_data['Player'][1]
    inventory(loaded, 324, 0)
    for key in ('Pos', 'Motion', 'Rotation', 'Health', 'Inventory', 'Dimension', 'Score',
                'Sleeping', 'SleepTimer', 'HurtTime', 'DeathTime', 'AttackTime'):
        require(loaded[key] == initial_player[key], 'Reloaded actual Player matches first ordinary save: ' + key)
    second = saved_readback(nbt, helper, saves, evidence / 'door-player-reload-paused.nbt', profile, opened=True)
    resaved = saved_readback(nbt, helper, evidence / 'native-snapshots/door-resaved',
                            evidence / 'door-player-reload-paused.nbt', profile, opened=True)
    require(second == resaved, 'Second ordinary save equals its retained completed disk snapshot')
    return dict(first_save=first,second_save=second,reloaded=True,restored_Door_operated=True,
                loaded_Player_matches_first_save=True)


def saved_readback(nbt, helper, saves, player_nbt, profile, *, opened=False):
    item,block,refused,_=PROFILES[profile]; placed=not refused
    paused=nbt.Nbt(nbt.read(player_nbt)).root(); inventory(paused,item,refused)
    data=nbt.inflate(nbt.read(saves/'alpha/level.dat'),31)['Data'][1]; player=data['Player'][1];inventory(player,item,refused)
    for key in ('Pos','Motion','Rotation','Health','Inventory','Dimension','Score','Sleeping','SleepTimer','HurtTime','DeathTime','AttackTime'):
        require(paused[key]==player[key], 'Paused Player matches ordinary save: '+key)
    records=helper.region_records(saves/'alpha/region');require((0,0) in records,'Target Chunk saved')
    level=nbt.Nbt(helper.record_raw(records[(0,0)])).root()['Level'][1]
    actual = saved_cells(level, block, refused, opened=opened)
    entities=[]
    for record in records.values():entities.extend(nbt.Nbt(helper.record_raw(record)).root()['Level'][1]['Entities'][1][1])
    return dict(cells=actual,count=refused,paused_Player_matches=True,complete_saved_entities=entities,reloaded=False)


def saved_cells(level, block, refused, *, opened=False):
    placed = not refused
    require(level['Blocks'][0] == level['Data'][0] == 7 and
            len(level['Blocks'][1]) == 32768 and len(level['Data'][1]) == 16384,
            'Complete saved Block and metadata planes')
    blocks=level['Blocks'][1]; metadata=level['Data'][1]
    actual=[]
    for y,expected_id,expected_metadata in ((63,2,0),(64,block if placed else 0,(5 if opened else 1) if placed else 0),
                                          (65,block if placed else 1,(13 if opened else 9) if placed else 0)):
        index=(2<<7)|y; value=(blocks[index],(metadata[index>>1]>>((index&1)*4))&15)
        require(value==(expected_id,expected_metadata), 'Independently decoded support/lower/upper ID and packed metadata')
        actual.append([0,y,2,*value])
    return actual


def self_test():
    world,nbt,helper=bed.modules(); refused_controls=0
    with tempfile.TemporaryDirectory(prefix='door-input-controls-') as folder:
        root=Path(folder)
        for profile,(item,_,_,_) in PROFILES.items():
            scene=root/profile;scene.mkdir();regions=scene/'region';regions.mkdir()
            raw=metadata(world,'Door scene',1304000000000,profile);level=scene/'level.dat';level.write_bytes(gzip.compress(raw,mtime=0));author_regions(world,regions,profile)
            input_check(nbt,helper,level,regions,profile)
            for old,new in ((world.tag(2,'id',struct.pack('>h',item)),world.tag(2,'id',struct.pack('>h',280))),
                            (world.tag(1,'Count',b'\1'),world.tag(1,'Count',b'\2')),
                            (world.tag(2,'Health',struct.pack('>h',20)),world.tag(2,'Health',struct.pack('>h',19)))):
                require(raw.count(old)==1,'Unique negative operand');level.write_bytes(gzip.compress(raw.replace(old,new),mtime=0))
                try:input_check(nbt,helper,level,regions,profile)
                except ValueError:refused_controls+=1
                else:raise ValueError('Corrupt authored Door scene accepted')
            level.write_bytes(gzip.compress(raw,mtime=0))
            try:input_check(nbt,helper,level,regions,'iron' if profile!='iron' else 'refused')
            except ValueError:refused_controls+=1
            else:raise ValueError('Wrong Door profile accepted')
    monitor = dict(selected=dict(work=[100,200,1920,1080]))
    for profile,(item,block,refused,yaw) in PROFILES.items():
        placed=1-refused
        player={'Health':[2,20],'Dimension':[3,0],'Sleeping':[1,0],'SleepTimer':[2,0],
                'Inventory':[9,[1,[]]]}
        inventory(player,item,0)
        for bad in ([9,[10,[]]],[9,[0,[]]],[9,[10,[{'Slot':[1,0],'id':[2,item],'Count':[1,1],'Damage':[2,0]}]]]):
            try:inventory(dict(player,Inventory=bad),item,0)
            except ValueError:refused_controls+=1
            else:raise ValueError('Uncleared or wrong empty source Inventory accepted')
        rows=[
            'DOOR_PLACEMENT_MONITOR window=frame x=110 y=210 width=854 height=480 target=100,200,1920,1080',
            'DOOR_PLACEMENT_MONITOR window=canvas x=110 y=210 width=854 height=480 target=100,200,1920,1080',
            f'DOOR_PLACEMENT_LOAD profile={profile} item={item} count=1 block={block} lower-air=1 upper={refused} selected=0 feet=64 yaw={int(yaw)} pitch=41 pre-bootstrap-only=1',
            'DOOR_PLACEMENT_FRAME phase=before source-px=1013 terrain=1 HUD=1 health=20 selected=0 item-slots=1 lower=0 upper=0',
            f'DOOR_PLACEMENT_INPUT phase=place SDK-right-tap=1 returned=1 block-uses=1 air-uses={refused} consumed={placed} used={placed} placed={placed} cleared={placed} HU-sounds=0 drained=1',
            f'DOOR_PLACEMENT_FRAME phase={"refused" if refused else "placed"} source-px=1013 terrain=1 HUD=1 health=20 selected=0 item-slots={refused} lower={placed} upper={9*placed}']
        if profile=='wood':
            rows.extend([
                'DOOR_PLACEMENT_INPUT phase=open SDK-right-tap=1 returned=1 block-uses=1 air-uses=0 consumed=0 used=0 placed=0 cleared=0 HU-sounds=0 drained=1',
                'DOOR_PLACEMENT_FRAME phase=opened source-px=1013 terrain=1 HUD=1 health=20 selected=0 item-slots=0 lower=5 upper=13',
                'DOOR_PLACEMENT_INPUT phase=close SDK-right-tap=1 returned=1 block-uses=1 air-uses=0 consumed=0 used=0 placed=0 cleared=0 HU-sounds=0 drained=1',
                'DOOR_PLACEMENT_FRAME phase=closed source-px=1013 terrain=1 HUD=1 health=20 selected=0 item-slots=0 lower=1 upper=9'])
        rows.extend([
            f'DOOR_PLACEMENT_PAUSE profile={profile} escape-sdk=1 source-pause=1 keyboard-drained=1 simulation-paused=1 health=20 count={refused}',
            f'DOOR_PLACEMENT_SAVE profile={profile} button-id=1 source-leave=366 saved-Player=1 saved-two-halves={placed} new-title=1',
            'DOOR_PLACEMENT_FINISH cleanup=1 windows-absent=1 checks=100'])
        if profile == 'wood':
            rows[-1:-1] = [
                'WORLD_RELOAD_SNAPSHOT phase=door-saved files=12 bytes=12345 actual-file-copy=1',
                'DOOR_PLACEMENT_FRAME phase=reloaded source-px=1013 terrain=1 HUD=1 health=20 selected=0 item-slots=0 lower=1 upper=9',
                'DOOR_PLACEMENT_RELOAD folder=alpha SDK-reselect=1 distinct-load=1 distinct-world=1 distinct-player=1 distinct-handler=1 distinct-input=1 distinct-controller=1 saved-player-read=1 renderer-rebuilt=1 lower=64:1 upper=64:9 count=0 used=1',
                'DOOR_PLACEMENT_INPUT phase=reload-open SDK-right-tap=1 returned=1 block-uses=1 air-uses=0 consumed=0 used=0 placed=0 cleared=0 HU-sounds=0 drained=1',
                'DOOR_PLACEMENT_FRAME phase=reload-opened source-px=1013 terrain=1 HUD=1 health=20 selected=0 item-slots=0 lower=5 upper=13',
                'DOOR_PLACEMENT_RELOAD_PAUSE profile=wood escape-sdk=1 source-pause=1 keyboard-drained=1 simulation-paused=1 health=20 count=0',
                'DOOR_PLACEMENT_RELOAD_SAVE profile=wood button-id=1 source-leave=366 saved-Player=1 saved-two-halves=1 new-title=1',
                'WORLD_RELOAD_SNAPSHOT phase=door-resaved files=12 bytes=12345 actual-file-copy=1']
        good='\n'.join(rows)+'\n'
        require(receipts(good,monitor,profile)['placed']==bool(placed), 'Complete finite outcome control')
        corruptions=[good.replace('SDK-right-tap=1','SDK-right-tap=2'),good.replace('returned=1','returned=0'),
                     good.replace('HUD=1','HUD=0'),good.replace('drained=1','drained=0'),
                     good.replace('HU-sounds=0','HU-sounds=1'),good.replace('source-leave=366','source-leave=0'),
                     good.replace('saved-Player=1','saved-Player=0'),good.replace('windows-absent=1','windows-absent=0'),
                     good+'DOOR_PLACEMENT_FAILURE retained=1\n', good+rows[4]+'\n',
                     good.replace('consumed='+str(placed),'consumed='+str(refused),1),
                     good.replace('cleared='+str(placed),'cleared='+str(refused),1)]
        if profile=='wood':
            corruptions.extend([good.replace('lower=5 upper=13','lower=1 upper=9'),good.replace('phase=closed','phase=unobserved'),
                good.replace('SDK-reselect=1','SDK-reselect=0'),good.replace('distinct-world=1','distinct-world=0'),
                good.replace('distinct-player=1','distinct-player=0'),good.replace('saved-player-read=1','saved-player-read=0'),
                good.replace('renderer-rebuilt=1','renderer-rebuilt=0'),good.replace('actual-file-copy=1','actual-file-copy=0'),
                good.replace('phase=reload-open ','phase=unobserved '),good.replace('DOOR_PLACEMENT_RELOAD_SAVE','INCOMPLETE')])
        for bad in corruptions:
            try:receipts(bad,monitor,profile)
            except ValueError:refused_controls+=1
            else:raise ValueError('Corrupt or incomplete Door outcome accepted')
        arrays=arrays_for(profile,0,0)
        blocks=bytearray(arrays['Blocks']);data=bytearray(arrays['Data'])
        if placed:
            for y,meta in ((64,1),(65,9)):
                index=(2<<7)|y;blocks[index]=block;data[index>>1]|=meta<<((index&1)*4)
        level={'Blocks':[7,bytes(blocks)],'Data':[7,bytes(data)]}
        saved_cells(level,block,refused)
        for plane,y in (('Blocks',63),('Blocks',64),('Blocks',65),('Data',64),('Data',65)):
            altered={key:list(value) for key,value in level.items()};values=bytearray(altered[plane][1]);index=(2<<7)|y
            values[index if plane=='Blocks' else index>>1]^=1 if plane=='Blocks' else 1<<((index&1)*4)
            altered[plane][1]=bytes(values)
            try:saved_cells(altered,block,refused)
            except ValueError:refused_controls+=1
            else:raise ValueError('Wrong saved Door support/half/metadata accepted')
        if profile == 'wood':
            open_data = bytearray(data)
            for y in (64,65):
                index=(2<<7)|y
                open_data[index>>1] ^= 4 << ((index&1)*4)
            opened = dict(level,Data=[7,bytes(open_data)])
            saved_cells(opened,block,refused,opened=True)
            for wrong,expected_open in ((level,True),(opened,False)):
                try:saved_cells(wrong,block,refused,opened=expected_open)
                except ValueError:refused_controls+=1
                else:raise ValueError('Closed/open restored Door metadata confused')
    print(f'Door inputs:3 saved scenes; {refused_controls} corrupt input/outcome/save controls rejected; no native process')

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
    require(args.executable and args.assets and args.work_dir,
            'Door scene requires executable, imported assets and work directory')
    monitor = display_scene.monitor()
    for profile in args.profile or PROFILES:
        run_scene(args, monitor, profile)


def run_scene(args, monitor, profile):
    world, nbt, helper = bed.modules()
    executable, assets = args.executable.resolve(strict=True), args.assets.resolve(strict=True)
    args.work_dir.mkdir(parents=True, exist_ok=True)
    evidence = Path(tempfile.mkdtemp(prefix='door-placement-' + profile + '-', dir=args.work_dir.resolve()))
    appdata = evidence / 'appdata'; game = appdata / '.minecraft'
    world.repeat_statistics(game, assets)
    (game / 'options.txt').write_bytes(b'viewDistance:3\ndifficulty:2\n')
    saves = game / 'saves'; saves.mkdir()
    for folder, display, played in (('older', 'Old world', 1303000000000), ('bravo', '', 1304000000000),
                                    ('alpha', 'Door placement', 1304000000000)):
        directory = saves / folder; directory.mkdir()
        raw = metadata(world, display, played, profile) if folder == 'alpha' else world.metadata(display, played, 19132)
        (directory / 'level.dat').write_bytes(gzip.compress(raw, mtime=0))
        (directory / 'preserve-chunk.dat').write_bytes(b'authored unrelated Door scene bytes\0\xff')
    region = saves / 'alpha/region'; region.mkdir()
    author_regions(world, region, profile)
    inputs = input_check(nbt, helper, saves / 'alpha/level.dat', region, profile)
    before_files = world.save_title_files(saves, evidence / 'before')
    source, resources = bed.fingerprints(display_scene.products(executable)), world.snapshot(assets)
    environment = os.environ.copy()
    environment.update(APPDATA=str(appdata), LOCALAPPDATA=str(appdata), USERPROFILE=str(appdata),
                       HOME=str(appdata), ALSOFT_DRIVERS='null',
                       SDL_DISPLAY_USABLE_BOUNDS=','.join(map(str, monitor['selected']['work'])))
    if profile == 'wood':
        snapshots = evidence / 'native-snapshots'
        snapshots.mkdir()
        environment.update(MC_WORLD_RELOAD_SAVES=str(saves), MC_WORLD_SAVE_TITLE_SNAPSHOTS=str(snapshots))
    report = dict(status='FAIL', scope=__doc__, inputs=inputs, monitor=monitor,
                  source_product_before=source, assets_before=resources)
    try:
        command = display_scene.command(executable, assets, evidence, appdata,
                                        arguments=(profile,), snapshots=profile == 'wood')
        result = world.retained_native_run(
            command, environment, evidence, saves, before_files, 'door-placement-' + profile,
            time.time_ns() // 1000000, bed.NATIVE_SECONDS, native_executable=executable)
        print(result.stdout, end=''); print(result.stderr, end='', file=sys.stderr)
        require(result.returncode == 0 and result.stderr == '', 'Actual native Door placement scene failed; retain this opportunity')
        report['native'] = receipts(result.stdout, monitor, profile)
        report['readback'] = readback(nbt, helper, saves, evidence, profile)
        after = world.save_title_files(saves, evidence / 'after-verified')
        require(all(after.get(name) == value for name, value in before_files.items()
                    if not name.startswith('alpha/') or name.endswith('/preserve-chunk.dat')),
                'Unrelated Worlds and files preserved')
        report['screenshots'] = {}
        for phase in (('before', 'placed', 'opened', 'closed', 'paused', 'title', 'reloaded', 'reload-opened',
                       'reload-paused', 'reload-title') if profile == 'wood' else ('before', 'refused' if profile == 'refused' else 'placed', 'paused', 'title')):
            path = evidence / ('door-' + phase + '.png'); data = path.read_bytes()
            require(data.startswith(b'\x89PNG\r\n\x1a\n') and struct.unpack('>II', data[16:24]) == (854, 480),
                    'Actual854x480 source scene frame: ' + phase)
            report['screenshots'][path.name] = hashlib.sha256(data).hexdigest()
        report['status'] = 'PASS'
    except BaseException as error:
        report['error'] = dict(type=type(error).__name__, message=str(error)); raise
    finally:
        report['source_product_after'] = bed.fingerprints(display_scene.products(executable))
        report['assets_after'] = world.snapshot(assets)
        unchanged = source == report['source_product_after'] and resources == report['assets_after']
        if not unchanged:
            report['status'] = 'FAIL'
        (evidence / 'report.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8', newline='\n')
        require(unchanged, 'Source/product/imported resources changed during native opportunity')
    print('Loaded Door placement ' + profile + ':PASS; ' + str(evidence / 'report.json'))


if __name__ == '__main__':
    main()
