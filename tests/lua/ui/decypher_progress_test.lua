-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("geometry", "hacker-elite:decypher-progress", "")
  host.test("landing", "hacker-elite:decypher-progress", "")
  return nil
end

local function geometry()
  local vectors = {
    {100, 17, 20}, {7, 10, 171}, {0, 1, -2147483648},
    {1, 2147483647, -2147483648}, {100, -1, -1}, {1, -2147483648, -2147483648},
  }
  for _, case in ipairs(vectors) do
    host.expect_integer("set_width", case[3])
    assert(host.step_decypher_progress(true, false, case[1], case[2]) == "")
  end
  return nil
end

local function landing()
  host.expect_string_integer("move_with", "float-rate", 1000)
  assert(host.step_decypher_progress(false, true, 300, 0) == "working")
  assert(host.step_decypher_progress(false, false, 300, 0) == "")
  return nil
end

return { cases = cases, geometry = geometry, landing = landing }
