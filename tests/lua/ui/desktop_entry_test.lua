-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("entry_forms", "hacker-elite:desktop-entry", "")
  host.test("recovery", "hacker-elite:desktop-entry", "")
  return nil
end

local function entry_forms()
  assert(host.desktop_entry("booted") == "gateway.boot")
  assert(host.desktop_entry("restored") == "gateway.restore")
  assert(host.desktop_entry("gateway-exchanged") == "gateway.upgrade")
  return nil
end

local function recovery()
  host.expect_text("reconnect", "234.773.0.666")
  assert(host.desktop_entry("gateway-recovered") == "gateway.upgrade")
  return nil
end

return { cases = cases, entry_forms = entry_forms, recovery = recovery }
