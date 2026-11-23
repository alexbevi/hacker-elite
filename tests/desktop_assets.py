# SPDX-License-Identifier: GPL-3.0-or-later
from tiff_probe import tiff


def desktop_assets(root):
    sizes = {"close": 13, "link": 13, "add": 13}
    sizes.update({f"hud/speed{i}": 15 for i in range(4)})
    sizes.update(
        {
            f"hud/{name}": 53 if name == "software" else 24
            for name in [
                "software",
                "hardware",
                "memory",
                "status",
                "finance",
                "newmail",
                "analyser",
                "email",
                "mission",
            ]
        }
    )
    for stem, size in sizes.items():
        for suffix, color in [
            ("", (220, 0, 0)),
            ("_h", (0, 0, 220)),
            ("_c", (0, 220, 0)),
        ]:
            target = root / f"graphics/{stem}{suffix}.tif"
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(tiff(size, size, 3, bytes(color) * size * size))
    for stem in ["worldmapsmall", "worldmapsmall_defcon"]:
        (root / f"graphics/{stem}.tif").write_bytes(
            tiff(188, 100, 3, bytes((20, 40, 60)) * 188 * 100)
        )
    copier = root / "graphics/software/cpy.tif"
    copier.parent.mkdir(parents=True, exist_ok=True)
    copier.write_bytes(tiff(20, 15, 3, bytes((30, 80, 180)) * 20 * 15))
