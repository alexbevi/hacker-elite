# SPDX-License-Identifier: GPL-3.0-or-later
"""Run a pack across process restarts and compare complete SDL frame readbacks."""

import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile


def frame(*rectangles):
    pixels = bytearray(64 * 48 * 3)
    for x, y, width, height, rgb in rectangles:
        for row in range(y, y + height):
            start = (row * 64 + x) * 3
            pixels[start:start + width * 3] = rgb.to_bytes(3, "big") * width
    return hashlib.sha256(pixels).hexdigest()


binary = Path(sys.argv[1]).resolve()
fixture = Path(__file__).parent / "fixtures/engine-packs/greenhouse"
with tempfile.TemporaryDirectory(prefix="pack café ") as folder:
    root = Path(folder)
    pack = root / "greenhouse"
    shutil.copytree(fixture, pack)
    save = root / "garden.json"
    manifest = pack / "manifest.json"
    config = json.loads(manifest.read_text())

    def launch(*events, record=save, rejected=False, interactive=False):
        before = record.read_bytes() if record.exists() else None
        args = [binary, pack, record]
        if not interactive:
            args.append("--replay")
        run = subprocess.run(args, cwd=root, input="\n".join(events) + "\n",
                             text=True, capture_output=True, timeout=10)
        if rejected:
            assert run.returncode == 1, (run.returncode, run.stderr)
            assert (record.read_bytes() if record.exists() else None) == before
            return run.stdout.splitlines(), run.stderr
        assert run.returncode == 0, run.stderr
        return json.loads(record.read_bytes()), run.stdout.splitlines()

    no_video = os.environ | {"SDL_VIDEO_DRIVER": "invalid-window-driver"}
    failed_display = subprocess.run([binary, pack, save, "--replay"], cwd=root, input="quit\n",
                                    env=no_video, capture_output=True, text=True, timeout=10)
    assert failed_display.returncode == 1 and "Initialize video:" in failed_display.stderr
    assert not failed_display.stdout and not save.exists()

    # The fresh clock is zero, but only nonzero uint32 dates can enter the queue.
    garden = pack / config["simulation"]["script"]
    source = garden.read_text()
    request = 'host.schedule("water", seed, now + 1)'
    boundary = root / "boundary.json"
    plant = ("key Space", "click 8 9", "quit")
    for deadline in (0, 4294967296):
        garden.write_text(source.replace(request, f'host.schedule("water", seed, {deadline})'))
        _, error = launch(*plant, record=boundary, rejected=True)
        assert "Pack script failed" in error
    garden.write_text(source.replace(request, 'host.schedule("water", seed, 4294967295)'))
    maximum, _ = launch(*plant, record=boundary)
    assert maximum["events"][-1] == {"name": "water", "payload": "bean", "deadline": 4294967295}
    assert launch("quit", record=boundary)[0] == maximum
    garden.write_text(source)

    # Exercise the real blocking SDL pump and a timer-driven close without replay.
    timer = pack / "src/app/timer.lua"
    timer.write_text("""
        local function open() host.wake(10) return "timer" end
        local function handle(mode, event)
          assert(event == "wake")
          host.command("plant", "bean")
          host.close()
          return mode
        end
        local function compose() return nil end
        return { open = open, compose = compose, handle = handle }
    """)
    config["entry"]["script"] = "src/app/timer.lua"
    manifest.write_text(json.dumps(config))
    timed, _ = launch(record=root / "timed.json", interactive=True)
    config["entry"]["script"] = "src/app/main.lua"
    manifest.write_text(json.dumps(config))

    planted, frames = launch("click -1 9", "click 8 9", "key Space", "click 3 6", "click 8 9", "quit", "key Space")
    bare = frame((4, 6, 16, 12, 0x654321))
    active = frame((4, 6, 16, 12, 0xFFBB20))
    seed = frame((4, 6, 16, 12, 0x654321), (8, 14, 3, 1, 0x10DD55))
    assert frames == [bare, bare, bare, active, active, seed, seed]
    assert planted == timed and planted["fields"] == {"crop": "bean", "height": 1}
    assert planted["events"] == [{"name": name, "payload": "bean", "deadline": 1}
                                 for name in ("water", "grow")]
    control = root / "control.json"
    shutil.copyfile(save, control)
    original, _ = launch("wake", "wake", "quit", record=control)
    assert original["fields"]["height"] == 3 and not original["events"]

    config["entry"]["script"] = "src/app/deferred.lua"
    manifest.write_text(json.dumps(config))
    deferred_save = root / "deferred.json"
    deferred, frames = launch("key Space", "repaint", "wake", "repaint", "wake", "quit", "key B",
                              record=deferred_save)
    grown_bean = frame((4, 6, 16, 12, 0x654321), (8, 12, 3, 3, 0x10DD55))
    assert frames == [bare, bare, bare, grown_bean]
    assert deferred == original

    before, error = launch("key B", record=deferred_save, rejected=True)
    assert before == [bare] and "Pack script failed" in error

    before, error = launch("press 8 9", rejected=True)
    assert before == [bare] and "Invalid replay event" in error
    config["entry"]["script"] = "src/app/gesture.lua"
    manifest.write_text(json.dumps(config))
    gesture, frames = launch(
        "press -1 9", "move 8 9", "click 8 9",
        "press 8 9", "move 12 13", "click 64 13",
        "press 8 9", "cancel", "click 8 9",
        "press 8 9", "move 12 13", "click 12 13", "quit",
        record=root / "gesture.json",
    )
    held = frame((8, 9, 16, 12, 0x654321))
    moved = frame((12, 13, 16, 12, 0x654321))
    assert frames == [bare, held, moved, bare, held, bare, held, moved, seed]
    assert gesture == planted

    config["entry"]["script"] = "src/app/regions.lua"
    manifest.write_text(json.dumps(config))
    regions, frames = launch(
        "press 0 0", "cancel", "press 12 9", "click 12 9", "press 20 9", "click 20 9",
        "key Space", "repaint", "press 8 9", "move 9 10", "click 8 9",
        "press 8 9", "click 8 9", "key C", "press 8 9", "click 8 9", "quit",
        record=root / "regions.json",
    )
    assert frames == [bare, bare, seed, frame((4, 6, 16, 12, 0x443322))]
    assert regions == planted

    entry = config["entry"]
    config["entry"] = {
        **entry,
        "script": "src/app/controls.lua",
        "imports": {"controls": "src/ui/controls.lua"},
    }
    manifest.write_text(json.dumps(config))
    keyboard_save = root / "keyboard.json"
    pointer_save = root / "pointer.json"
    keyboard, keyboard_frames = launch("key Tab", "key Return", "quit", record=keyboard_save)
    pointer, pointer_frames = launch(
        "click 30 9", "click 45 9", "key Return", "click 45 9", "quit", record=pointer_save,
    )
    soil = (4, 6, 16, 12, 0x654321)
    help_focused = (28, 6, 12, 8, 0xFFBB20)
    plant_available = (44, 6, 12, 8, 0x4B8254)
    plant_disabled = (44, 6, 12, 8, 0x405040)
    menu_frame = frame(soil, help_focused, plant_available)
    plant_focused = frame(soil, (28, 6, 12, 8, 0x4B8254), (44, 6, 12, 8, 0xFFBB20))
    help_panel = frame(soil, (28, 18, 12, 8, 0xFFBB20))
    planted_menu = frame(soil, (8, 14, 3, 1, 0x10DD55), help_focused, plant_disabled)
    assert keyboard_frames == [menu_frame, plant_focused, planted_menu]
    assert pointer_frames == [menu_frame, help_panel, menu_frame, planted_menu]
    assert keyboard == pointer == planted
    grown_menu = frame(soil, (8, 12, 3, 3, 0x10DD55), help_focused, plant_disabled)
    for record in (keyboard_save, pointer_save):
        restored, frames = launch("key Tab", "click 45 9", "wake", "wake", "quit", record=record)
        assert frames == [planted_menu, planted_menu, grown_menu]
        assert restored == original

    for imports in (
        {"controls": "src/../src/ui/controls.lua"},
        {"bad key": "src/ui/controls.lua"},
        {"controls": "src/ui/missing.lua"},
        {"controls": "src/ui/controls.lua", "alias": "src/ui/controls.lua"},
        {f"module_{i}": "src/ui/controls.lua" for i in range(17)},
    ):
        config["entry"]["imports"] = imports
        manifest.write_text(json.dumps(config))
        frames, _ = launch("quit", record=keyboard_save, rejected=True)
        assert frames == []
    config["entry"] = entry

    # A presentation-only edit leaves the saved rules and queued order intact.
    config["entry"]["script"] = "src/app/overview.lua"
    manifest.write_text(json.dumps(config))
    equal, frames = launch("wake", "quit")
    assert equal == {**planted, "now": 1}
    assert frames == [frame((20, 12, 8, 1, 0x00AAFF))] * 3

    # A declared image shares paint order with rectangles and survives a deferred frame.
    images = pack / "src/app/images.lua"
    images.write_text("""
        local function handle(screen, event)
          if event == "key" then host.defer_frame() end
          if event == "quit" then host.close() end
          return screen
        end
        local function compose()
          host.rect(9, 8, 6, 2, 0xffffff)
          host.image("swatches", 10, 8, 4, 2)
          host.rect(13, 8, 1, 2, 0x0000ff)
          return nil
        end
        return { open = function() return "images" end, handle = handle, compose = compose }
    """)
    assets = pack / "assets"
    assets.mkdir()
    image = assets / "swatches.bmp"
    # One padded BGR row, red then green.
    bmp = (struct.pack("<2sIHHI", b"BM", 62, 0, 0, 54)
           + struct.pack("<IiiHHIIIIII", 40, 2, 1, 1, 24, 0, 8, 0, 0, 0, 0)
           + bytes.fromhex("0000ff 00ff00 0000"))
    image.write_bytes(bmp)
    config["entry"]["script"] = "src/app/images.lua"
    config["entry"]["images"] = {"swatches": "assets/swatches.bmp"}
    manifest.write_text(json.dumps(config))
    unchanged, frames = launch("key Space", "repaint", "quit")
    assert unchanged == equal
    expected = frame((9, 8, 1, 2, 0xFFFFFF), (10, 8, 2, 2, 0xFF0000),
                     (12, 8, 1, 2, 0x00FF00), (13, 8, 1, 2, 0x0000FF), (14, 8, 1, 2, 0xFFFFFF))
    assert frames == [expected] * 3

    for invalid in (bmp[:-1], bmp[:18] + struct.pack("<i", 100000) + bmp[22:]):
        image.write_bytes(invalid)
        frames, error = launch("quit", rejected=True)
        assert not frames and "Unsupported BMP for entry image swatches" in error
    image.write_bytes(bmp)
    outside_assets = root / "outside-assets"
    outside_assets.mkdir()
    (outside_assets / image.name).write_bytes(bmp)
    unsafe_paths = ["assets/../../outside-assets/swatches.bmp"]
    if sys.platform != "win32":
        (assets / "alias").symlink_to(outside_assets, target_is_directory=True)
        unsafe_paths.append("assets/alias/swatches.bmp")
    for path in unsafe_paths:
        config["entry"]["images"]["swatches"] = path
        manifest.write_text(json.dumps(config))
        frames, error = launch("quit", rejected=True)
        assert not frames and "pack file path" in error.lower()
    del config["entry"]["images"]

    # Center a shaped ligature by its advance and clip its ink before the next draw.
    text = pack / "src/app/text.lua"
    text.write_text("""
        local function open() return "text" end
        local function handle(screen, event)
          if event == "quit" then host.close() end
          return screen
        end
        local function compose()
          local font = "body"
          local ascent = host.font_ascent(font)
          assert(ascent == 16 and host.font_height(font) == 20)
          local width = host.text_width(font, "fi", "ltr", "Latn", "en")
          assert(width == 10 and host.text_width(font, "", "ltr", "Latn", "en") == 0)
          host.rect(26, 13, 12, 8, 0xffffff)
          host.draw_text(font, "fi", "ltr", "Latn", "en", (64 - width) // 2, 8 + ascent,
                         0xff0000, 25, 14, 8, 6)
          host.rect(31, 16, 4, 2, 0x0000ff)
          return nil
        end
        return { open = open, handle = handle, compose = compose }
    """)
    font = assets / "shaping.ttf"
    shutil.copyfile(fixture.parents[1] / "shaping.ttf", font)
    config["entry"]["fonts"] = {"body": {"file": "assets/shaping.ttf", "pixels": 16}}
    config["entry"]["script"] = "src/app/text.lua"
    manifest.write_text(json.dumps(config))
    same, frames = launch("repaint", "quit")
    assert same == equal
    assert frames == [frame((26, 13, 12, 8, 0xFFFFFF), (27, 14, 6, 6, 0xFF0000), (31, 16, 4, 2, 0x0000FF))] * 3

    font_bytes = font.read_bytes()
    font.write_bytes(b"invalid font")
    frames, error = launch("quit", rejected=True)
    assert not frames and "Entry font body" in error
    font.write_bytes(font_bytes)

    # Reload only the English strings using the same executable, Lua source and save.
    config["entry"]["script"] = "src/app/catalog.lua"
    config["entry"]["catalog"] = "locales/en.json"
    manifest.write_text(json.dumps(config))
    catalog_file = pack / "locales/en.json"
    catalog_file.parent.mkdir()
    heading = {"format": "icu-mf1", "arguments": {"height": "integer", "crop": "string"},
               "text": "{height, plural, one {{crop, select, bean {fi} other {V}}} other {V}}"}
    catalog = {"format_version": 1, "locale": "en", "messages": {
        "screen.crop": "bean", "screen.heading": heading,
        "screen.ratio": {"format": "icu-mf1", "text": "{value, number}", "arguments": {"value": "number"}},
    }}
    for caption, ink in (("fi", 7), ("A", 5)):
        heading["text"] = "{height, plural, one {{crop, select, bean {" + caption + "} other {V}}} other {V}}"
        catalog_file.write_text(json.dumps(catalog))
        same, frames = launch("quit")
        assert same == equal
        assert frames == [frame((27, 4, ink, 12, 0xFF0000))] * 2

    catalog_file.write_text(json.dumps({**catalog, "locale": "fr"}))
    frames, error = launch("quit", rejected=True)
    assert not frames and "locale does not match manifest declaration 'en'" in error
    catalog_file.write_text(json.dumps(catalog))

    config["simulation"] = {"script": "src/game/harvest.lua", "state_schema": 2}
    manifest.write_text(json.dumps(config))
    bad = root / "bad.json"
    for change in ({"owner": "foreign"}, {"schema": 3}, {"now": -1},
                   {"events": [{"deadline": 1, "name": "gone", "payload": "bean"}]}):
        bad.write_text(json.dumps({**equal, **change}))
        launch("quit", record=bad, rejected=True)

    # A draw failure after dispatch must discard the migration and new event too.
    broken = pack / "src/app/broken.lua"
    config["entry"]["script"] = "src/app/broken.lua"
    manifest.write_text(json.dumps(config))
    unused_argument = 'host.string_arg("crop", "bean")'
    for failure in (
        "host.rect(63, 1, 2, 3, 1)",
        'host.image("undeclared", 0, 0, 1, 1)',
        'host.format("screen.missing")',
        'host.string_arg("height", "1"); host.string_arg("crop", "bean"); host.format("screen.heading")',
        unused_argument,
        r'host.text_width("body", "\xff", "ltr", "Latn", "en")',
        'host.draw_text("body", "A", "ltr", "Latn", "en", 0, 12, 0, 63, 0, 2, 16)',
        'host.region("outside", 63, 1, 2, 3)',
        'host.region("invalid id", 0, 0, 1, 1)',
        'host.region("duplicate", 0, 0, 1, 1); host.region("duplicate", 1, 1, 1, 1)',
        'for i = 1, 129 do host.region("region." .. i, 0, 0, 1, 1) end',
        'host.set_integer("height", 0)',
        "while true do end",
    ):
        broken.write_text("""
          local function open() host.wake(1) return "start" end
          local function handle()
            host.advance(1)
            host.close()
            return "after"
          end
          local function compose(mode)
            if mode == "after" then """ + failure + """ end
            return nil
          end
          return { open = open, handle = handle, compose = compose }
        """)
        before, error = launch("wake", rejected=True)
        expected_error = "Unused view text arguments" if failure == unused_argument else "Pack script failed"
        assert before == [frame()] and expected_error in error, (failure, before, error)

    del config["entry"]["fonts"]
    del config["entry"]["catalog"]
    config["entry"]["script"] = "src/app/overview.lua"
    manifest.write_text(json.dumps(config))
    lock = root / "garden.json.writing"
    lock.mkdir()
    _, error = launch("wake", "quit", rejected=True)
    assert "Save already in progress" in error
    lock.rmdir()

    # Wait until the first frame proves this process opened the old generation.
    with subprocess.Popen([binary, pack, save, "--replay"], stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, cwd=root) as stale:
        assert stale.stdout.readline().strip() == frame((20, 12, 8, 1, 0x00AAFF))
        grown, frames = launch("wake", "quit")
        _, error = stale.communicate("quit\n", timeout=10)
        assert stale.returncode == 1 and "Save changed" in error
        assert json.loads(save.read_bytes()) == grown
    assert grown["gameplay"] != planted["gameplay"] and grown["schema"] == 2
    assert grown["fields"] == {"height": 6, "crop": "bean", "yield": 0}
    assert grown["events"] == [{"deadline": 2, "name": "pick", "payload": "bean"}]
    assert frames[-1] == frame((20, 12, 8, 6, 0x00AAFF))
    picked, _ = launch("wake", "quit")
    assert picked["fields"]["yield"] == 6 and not picked["events"]
    assert launch("quit")[0] == picked

    config["entry"]["script"] = "src/../src/app/overview.lua"
    manifest.write_text(json.dumps(config))
    launch("quit", rejected=True)
    config["entry"]["script"] = "src/app/overview.lua"
    if sys.platform != "win32":
        alias = pack / "src/app/alias.lua"
        alias.symlink_to(pack / config["entry"]["script"])
        config["entry"]["script"] = "src/app/alias.lua"
        manifest.write_text(json.dumps(config))
        launch("quit", rejected=True)

    print("Standalone pack input, SDL frames, timer, command, restore, edits and rollback passed")
