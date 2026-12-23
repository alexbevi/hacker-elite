-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:software.checkout"
  host.test("file", target, "")
  host.test("upgrade", target, "")
  host.test("replacement", target, "reserved-slot")
  return nil
end

local function file()
  host.expect_integer("place", 7)
  host.expect_integer("debit", 600)
  host.apply("trace-tracker", 2, "", 7, 600)
  return nil
end

local function upgrade()
  host.expect_string("grant", "HUD_LANView")
  host.expect_integer("debit", 50000)
  host.apply("hud-lanview", 1, "HUD_LANView", -1, 50000)
  return nil
end

local function replacement()
  host.expect_integer("place", 12)
  host.expect_integer("debit", 700)
  host.apply("password-breaker", 1, "", 3, 700)
  return nil
end

return { cases = cases, file = file, upgrade = upgrade, replacement = replacement }
