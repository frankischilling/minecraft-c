# Powering an Iron Door with a Button

Pressing a Button on a wall of Wooden Planks opens the adjacent Iron Door. In a Windows single-player run, the press started at World time 0. At time 1 the Button was powered, the Door was open and the Button’s scheduled release was due at time 20. The client ran another 50 frames. At time 20 the Button released and both Door halves closed.

The Player saved and quit, reselected the same World and saved again. Independent reads of both saves found the released Button (block 77, metadata 1), both closed Iron Door halves (block 71, metadata 1 and 9), and the Wooden Planks support (block 5, metadata 0). The Player retained full health and an empty inventory. The client captured eight frames covering the press, release, saves and reload. [Gameplay and save checks](../../tests/tools/client/test_iron_door_pulse.py)

## Comparison with Beta 1.7.3

Four fresh original-client JVM runs supplied eight operations per run. Repeating the press left the original deadline in place. Scheduled updates at World times 0 and 19 left the Door open. The update at time 20 released the Button and closed both halves. A second update at time 20 found the queue empty. The C implementation matched the block states, callback order, Random state and scheduled record. This replay sets the clock at 19 and 20. The graphical run used ordinary Timer and World ticks throughout. [Original comparison](../../tests/reference/world/iron_door_pulse/README.md)

The graphical fixture starts with 441 populated Chunks. That covers the radius-nine random-tick area and one extra Chunk at each edge for neighbor reads. An earlier 289-Chunk setup generated nearby terrain during the first World tick and added 14,000 unrelated scheduled updates. The larger input isolates the Button’s scheduled record so its identity and removal can be checked. Natural Worlds can contain many simultaneous updates.

Beta also registers the Button for random block ticks. If the World
samples the powered Button before its deadline, that tick closes the Door.
The test observes the ordinary random update before and after the call and
checks that the same scheduled entry is still present. At its deadline the
World removes the entry. One Windows run recorded the random release at World time 5 and the removal of the same entry at time 22. The saved Door was closed. [Button
tick behavior](../world/buttons.md)

The retained World-tick execution path still stops at the indirect-power and auxiliary-effect calls. Audio playback and original-pixel comparison remain separate work. [Door behavior and limits](../world/doors.md)

## Run the checks

The public `world.iron_door_pulse` test runs the native comparison. The packet has 39 corruption checks. The graphical input and saved-state reader has 62 and can run independently of a display. When a drawn frame contains several Timer ticks, the test checks the total completed block activations across those ticks. It also checks that the single click opened both halves and scheduled the release.

Enable `MC_ENABLE_CLIENT_IRON_DOOR_PULSE_TESTS` in a Windows or Linux build with display tests and imported resources. On Linux, the Release client opened the Door, reached the scheduled release at World time 23 and saved and reloaded both closed halves. The Linux run uses a private Xvfb display with Mesa software OpenGL. The Windows test takes the foreground-desktop lock. [Display requirements](../world/doors.md#single-player-save-and-reload)

```sh
cmake --build build --target mc_test_iron_door_pulse mc_test_client_iron_door_pulse
ctest --test-dir build --output-on-failure -R 'iron_door_pulse'
```
