-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:desktop-dialler-launch"
  host.test("expanded_map", target, "")
  host.test("compact_map", target, "")
  return nil
end

local function expanded_map()
  assert(host.dialler_launch("map", true) == "collapse")
  assert(host.dialler_launch("saved-link", true) == "collapse")
  assert(host.dialler_launch("account", true) == "keep")
  return nil
end

local function compact_map()
  for _, source in ipairs({"map", "saved-link", "account"}) do
    assert(host.dialler_launch(source, false) == "keep")
  end
  return nil
end

return {cases = cases, expanded_map = expanded_map, compact_map = compact_map}
