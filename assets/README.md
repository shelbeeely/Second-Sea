# Prepared Second Sea assets

From the repository root, use Python 3.9 or newer.

```sh
python3 assets/unpack.py
export SECOND_SEA_LIGHTHOUSE=local-assets/coast.tri
export SECOND_SEA_NEON=local-assets/neon.bin
python3 -m director.trailer
```

The render workflow installs the production pack once before packaging workers. It excludes the compressed packs from worker transfers. Each job uses the same two environment settings. A local install keeps existing files. Use a fresh directory with `--out` to compare a clean unpack against local edits.

- `production.tar.xz` contains the exterior tower, emissive sign kit, entrance OBJ and eight 960 × 540 RGB24 projector stills.
- `projector.tar.xz` contains the same eight pictures again, sharper and straightened, 816 × 560 RGB24 and without the glow of the projector: what is printed on Ryan's film. Made by `director/import_projector.py`. The voice beside them is not in the repository.
- `jack.jtx.xz` installs `local-assets/jack.jtx`. JTX1 contains 7,116 little-endian float32 UV pairs in SSJ5 order, then two 2048 × 2048 sRGB RGB8 diffuse maps (body including hands, then head). The renderer wraps UVs and filters in linear light. Normal maps and packed masks remain unused. To rebuild with Python 3.10+, NumPy and Pillow, unpack the rig first, run `python3 director/jack_texture.py "/path/to/Jack Ryan (Full Body)"` and update the matching SHA256SUMS line. Remove the previous local jack.jtx before unpacking a replacement.
- `jack.bin.xz` contains one 69-joint mesh and 120 Hz recovery, surface, travel, stand and board clips, packed by `director/dress_jack.py`. All cameras use it, Jack's own without the head. Missing or invalid data is fatal. See [rig setup](../docs/LIGHTHOUSE.md#underwater-recovery-v4).
- `wardrobe.bin.xz` and `cloth.bin.xz` are ten people of the fifties for Jack's rig and the scanned fabrics they wear. The film does not draw them yet, so they are installed only with `python3 assets/unpack.py --wardrobe` (130 MB). Rebuild with `python3 -m director.wardrobe` and `python3 -m director.fabric_scans FOLDER`, then update their SHA256SUMS lines. `hand.bin.xz` holds their hands, a man's and a woman's, made from "Rigged hand" by Elena FF: it is under **CC BY-SA 4.0** and in a file of its own for that reason (MODEL-02 in [the register](../docs/ASSET_REGISTER.md)). The model itself is not in Git; `python3 -m director.hands rigged_hand.glb` makes the file from it. `things.bin.xz` is what they put on, masks, hats and props: own work, made by `python3 -m director.accessories`. See [the wardrobe](../docs/WARDROBE.md).
- `rooms.bin.xz` contains the joined Welcome and Medical structural triangles. Rebuild with `python3 director/prepare_rooms.py local-assets/Second-Sea.glb assets/rooms.bin.xz` after the [joined export](../docs/LEVELS.md#continuous-world-study). Update the matching SHA256SUMS entry and replace the old local rooms.bin before unpacking. Raw maps stay local.
- `center.rgb.xz` supplies the 768 × 1024 center advertisement.
- `python3 assets/unpack.py --studies` also joins the four study parts and installs the editable Lighthouse-v3 layout, OBJ meshes, scene.json and source-ride.json, Motion tracks and Neon sources. These files stay off render workers. See [scene controls](../docs/LIGHTHOUSE.md).

The installer verifies SHA-256 before extracting. Preserve local edits before updating. The historical hand payload in the production archive is no longer installed or used. The original game map, raw model uploads and reference footage are excluded.

## Underwater camera check

The wide view uses the exterior swimmer at frames 108–251. It shares that opening with follow. The passenger view uses arm triangles from the same V4 pose, mounted at the head. The city and exterior placements remain the existing lenses. Inspect frame 155 for body framing and 222 for the city after the swimmer passes. The Director raw camera uses the shared delivery offset of −1596 frames.

```sh
build/director build/trailer.json raw -1488 -1344 480 | ffmpeg -f rawvideo -pixel_format rgb24 -video_size 480x204 -framerate 24 -i - -pix_fmt yuv420p wide.mp4
```

Requires the built director and baked cache. This six-second review is silent.

## Film music

The bake reads `assets/welcome.opus` directly. It contains the approved 110-second
stereo cue, including its three-second fade-in and eight-second fade-out.
The source recording stays private. To prepare a replacement from the same
1:53 album track, run `python3 assets/prepare_welcome.py /path/to/private.mp3`
and refresh its entry in SHA256SUMS. See [timing](../docs/DELIVERY.md#welcome-to-rapture).
