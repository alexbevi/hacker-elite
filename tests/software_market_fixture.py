# SPDX-License-Identifier: GPL-3.0-or-later
"""A one-offer market for testing the purchase boundary independently of game source."""

import copy

from gameplay_pack_fixture import gameplay_pack


def market_pack(folder, model, *, purchase='return "purchased"', quote=None, manifest=None,
                size=2, upgrade="", name_key="hacker-elite:software.market.product.password-breaker.name",
                duplicate=False, empty=False, preamble=""):
    if manifest is None:
        manifest = gameplay_pack(folder)
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["script_api"], manifest["lua"] = 1, "5.5"
    for feature in ("behaviors-v1", "software-market-v1"):
        if feature not in manifest["requires"]:
            manifest["requires"].append(feature)

    behavior = copy.deepcopy(model["behaviors"]["software.market"])
    operation = "purchase"
    if quote is not None:
        manifest["requires"].append("software-market-quotes-v2")
        operation = "quote"
    del behavior["exports"]["quote" if operation == "purchase" else "purchase"]
    del behavior["exports"][operation]["optional"]
    behavior["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"market": behavior}
    manifest["replacements"] = {"hacker-elite:software.market": "market"}

    product = f'host.product("password-breaker", "Password_Breaker", 4, "{name_key}", "{upgrade}")'
    catalogue = "" if empty else f"""
  host.charge_description("hacker-elite:software.market.charge.description")
  {product}
  {product if duplicate else ""}
  host.version("password-breaker", 1, 1500, {size}, "hacker-elite:software.market.product.password-breaker.description.v1")
"""
    (folder / "scripts").mkdir(exist_ok=True)
    (folder / behavior["script"]).write_text(f"""{preamble}
local function catalogue()
  {catalogue}
  return nil
end

local function decide()
  {quote if quote is not None else purchase}
end

return {{catalogue = catalogue, {operation} = decide}}
""")
    return manifest
