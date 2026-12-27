-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("entry_forms", "hacker-elite:desktop-entry", "")
  host.test("recovery", "hacker-elite:desktop-entry", "")
  return nil
end

local function entry_forms()
  assert(host.view_decision("booted") == "gateway.boot")
  assert(host.view_decision("restored") == "gateway.restore")
  assert(host.view_decision("gateway-exchanged") == "gateway.upgrade")
  return nil
end

local function recovery()
  host.expect_text("reconnect", "234.773.0.666")
  assert(host.view_decision("gateway-recovered") == "gateway.upgrade")
  return nil
end

return { cases = cases, entry_forms = entry_forms, recovery = recovery }
