"""Run a single-player scene on the Windows desktop or an isolated Linux X11 display."""
import os
from pathlib import Path
import shutil
import sys

import test_bed_placement as bed
import test_bed_sleep as night


def monitor():
    if sys.platform == 'linux':
        return {'platform': 'Linux X11/Xvfb', 'selected': {'work': [0, 0, 1280, 800]}}
    bed.require(os.name == 'nt', 'Door scenes support Windows and Linux')
    return night.second_monitor()


def command(executable, assets, evidence, appdata, *, arguments=(), snapshots=False):
    if sys.platform != 'linux':
        return [str(executable), str(assets), *arguments, str(evidence)]

    import pwd

    home = pwd.getpwuid(os.getuid()).pw_dir
    bwrap = shutil.which('bwrap')
    xvfb = shutil.which('xvfb-run')
    bed.require(bwrap and xvfb and shutil.which('xauth'),
            'Linux Door scenes require bubblewrap, xvfb-run and xauth')
    runtime = appdata / 'runtime'
    runtime.mkdir(mode=0o700)

    # The client obtains its home directory from getpwuid_r. Mount the fresh
    # profile at that exact path in the child's private mount namespace.
    build_mount = '/tmp/mc-door-build'
    asset_mount = '/tmp/mc-door-assets'
    output_mount = '/tmp/mc-door-output'
    command = [
        bwrap, '--die-with-parent', '--ro-bind', '/', '/', '--dev', '/dev',
        '--proc', '/proc', '--tmpfs', '/tmp', '--bind', str(appdata), home,
        '--ro-bind', str(executable.parent), build_mount,
        '--ro-bind', str(assets), asset_mount, '--bind', str(evidence), output_mount,
        '--chdir', home, '--setenv', 'HOME', home,
        '--setenv', 'XDG_RUNTIME_DIR', str(Path(home) / 'runtime'),
        '--setenv', 'SDL_VIDEO_DRIVER', 'x11', '--unsetenv', 'WAYLAND_DISPLAY',
        '--setenv', 'LIBGL_ALWAYS_SOFTWARE', '1', '--setenv', 'ALSOFT_LOGLEVEL', '0',
    ]
    library_dir = Path('_deps/mc_openal-build/build')
    if (executable.parent / library_dir / 'libopenal.so.1').is_file():
        command.extend(['--setenv', 'LD_LIBRARY_PATH', str(Path(build_mount) / library_dir)])
    if snapshots:
        command.extend([
            '--setenv', 'MC_WORLD_RELOAD_SAVES', str(Path(home) / '.minecraft/saves'),
            '--setenv', 'MC_WORLD_SAVE_TITLE_SNAPSHOTS', output_mount + '/native-snapshots',
        ])
    return command + [
        '--', xvfb, '-a', '-s', '-screen 0 1280x800x24',
        str(Path(build_mount) / executable.name), asset_mount, *arguments, output_mount,
    ]


def products(executable):
    paths = bed.input_paths(executable)
    openal = executable.parent / '_deps/mc_openal-build/build/libopenal.so.1'
    if sys.platform == 'linux' and openal.is_file():
        paths.add(openal.resolve(strict=True))
    return paths
