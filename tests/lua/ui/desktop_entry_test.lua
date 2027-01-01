-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("entry_forms", "hacker-elite:desktop-entry", "")
  host.test("recovery", "hacker-elite:desktop-entry", "")
  host.test("entry_reason", "hacker-elite:desktop-entry-reason", "")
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

local function entry_reason()
  assert(host.decision_three_flags(false, false, false) == "booted")
  assert(host.decision_three_flags(true, false, false) == "restored")
  assert(host.decision_three_flags(true, true, false) == "gateway-exchanged")
  assert(host.decision_three_flags(true, false, true) == "gateway-recovered")
  assert(host.decision_three_flags(true, true, true) == "gateway-exchanged")
  return nil
end

return { cases = cases, entry_forms = entry_forms, recovery = recovery, entry_reason = entry_reason }
