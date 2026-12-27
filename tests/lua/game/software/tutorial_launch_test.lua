-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("tutorial_admission", "hacker-elite:software.tutorial", "")
  return nil
end

local function tutorial_admission()
  assert(host.select("Tutorial", 1.0) == "tutorial")
  assert(host.select("Tutorial", 2.5) == "tutorial")
  assert(host.select("tutorial", 1.0) == "legacy")
  assert(host.select("Decrypter", 1.0) == "legacy")
  return nil
end

return {cases = cases, tutorial_admission = tutorial_admission}
