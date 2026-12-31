-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("target_intents", "hacker-elite:voice.analyser-file-target", "")
  return nil
end

local function target_intents()
  assert(host.choose(1.999, "awaiting", true, false) == "ignore")
  assert(host.choose(1.0, "ready", false, true) == "ignore")
  assert(host.choose(2.0, "awaiting", true, false) == "load")
  assert(host.choose(2.0, "awaiting", false, false) == "ignore")
  assert(host.choose(2.0, "ready", true, true) == "store")
  assert(host.choose(2.0, "ready", true, false) == "ignore")
  assert(host.choose(2.0, "downloading", false, false) == "ignore")
  return nil
end

return { cases = cases, target_intents = target_intents }
