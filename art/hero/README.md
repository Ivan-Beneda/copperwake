# The Copperwake courier

A sealed letter on the back of the helmet tells the courier’s story from the chase camera. The five brass vanes turn as the courier walks, the split scarf trails over one shoulder, and two pairs of enamelled panels unfold into a glider. The front carries a four-point beacon that repeats the glint in the eyes.

[Courier.glb](../../Content/Messenger/Courier.glb) contains the original model and its rigid hierarchy. The courier stands 1.153 m high in the bind pose. Its 25 moving parts share 20 finishes across 19,266 triangles. The model uses solid geometry for the decorative inlays, bolts, springs and lights. All materials travel inside the GLB.

## Build and inspect

The game loads the supplied GLB directly. To regenerate it, run Blender from the project root. The command overwrites `Content/Messenger/Courier.glb`. Append `-- path/to/preview.glb` to export a separate copy.

```sh
blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python art/hero/courier.py
```

The build uses Blender 5.3 and its bundled glTF exporter. [courier.py](courier.py) assembles the model from four sources.

| Source | What to edit |
| --- | --- |
| [hardware.py](hardware.py) | Palette, rounded profiles, polygon panels, tubing, mesh assembly |
| [shell.py](shell.py) | Helmet, eyes, letter, chest lantern, collar and turbine |
| [linkage.py](linkage.py) | Arm joints, fingers, leg springs and boots |
| [flight.py](flight.py) | Wing panels, raised hinges and three lengths of scarf |

Blender checks for open edges and degenerate faces during construction. The exporter then runs [verify.py](verify.py). To inspect a bundled or newly exported model separately, use Python 3.8 or later with the standard library.

```sh
python -B art/hero/verify.py
python -B art/hero/verify.py path/to/preview.glb
```

The verifier checks the file layout, parent relationships, leg lengths, index bounds, normals, light materials, rest height and 2.5 MB size budget expected by the game. It targets this specific model and reader.

## Rig and motion

Each mesh has its own local pivot. Paired nodes use `_L` and `_R` suffixes.

```text
Body
├── Head → Eye_L, Eye_R
├── Pack → Rotor
│        → Wing_L/R → WingTip_L/R
├── ScarfA → ScarfB → ScarfC
├── UpperArm_L/R → Forearm_L/R → Hand_L/R
└── Thigh_L/R → Shin_L/R → Foot_L/R
```

The bind pose extends both wings and places the origin between the soles. Blender coordinates use metres with +Y forward, +X right and +Z up. The glTF export uses +Y up. [Messenger.cpp](../../Source/Copperwake/Messenger.cpp) converts glTF coordinates to Unreal centimetres as `100 × (−z, x, y)`.

[CourierPose.h](CourierPose.h) is a header-only C++20 sampler. Call `CourierArt::sample(jointName, motion)` for each part every frame. Add the returned translation to the rest offset in the parent frame. Apply pitch, yaw and roll in Unreal degrees. Apply `stretch` along local Z for blinking. The game positions the whole hierarchy at the courier’s feet.

| Motion input | Meaning |
| --- | --- |
| `time` | Elapsed seconds for breathing, blinking, scarf motion and the rotor |
| `stride`, `speed` | Two steps per cycle, with speed scaled from 0 to 1. One cycle covers `88 + 67 × speed` cm |
| `airborne`, `lift` | Amount of airborne motion and vertical speed from −1 while falling to +1 while rising |
| `glide`, `bank` | Wing opening from 0 to 1 and turn direction from −1 on the left to +1 on the right |
| `land`, `reach`, `joy` | Landing compression, hand extension and celebration, each from 0 to 1 |

The legs use two 17.5 cm links with a 7.5 cm ankle height. The forward knee solution cancels pelvis roll during stance. Each glider hinge sits 2.2 cm above its wing to leave room for the brass trim when folded.

[PoseChecks.h](PoseChecks.h) runs through [JourneyTests.cpp](../../Tests/JourneyTests.cpp). From a Windows developer shell, run `.\Tests\Run.ps1`. The tests reconstruct the soles independently, check foot travel and contact, exercise the gestures and sample all 25 parts across 4,096 combinations of motion inputs.

The courier design, procedural geometry and motion code were created for Copperwake with OpenAI Codex assistance.
