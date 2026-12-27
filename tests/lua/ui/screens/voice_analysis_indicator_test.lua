-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("outcomes", "hacker-elite:voice-analysis-indicator", "")
  return nil
end

local function outcomes()
  assert(host.layout("handle", "awaiting") == "off")
  assert(host.layout("handle", "playing") == "off")
  assert(host.layout("handle", "denied") == "off")
  assert(host.layout("handle", "granted") == "on")
  return nil
end

return {cases = cases, outcomes = outcomes}
