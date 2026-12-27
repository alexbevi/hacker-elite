-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("transitions", "hacker-elite:gateway.restore", "")
  return nil
end

local function transitions()
  assert(host.restore(false, true, true) == "keep")
  assert(host.restore(true, false, false) == "keep")
  assert(host.restore(true, true, false) == "exchange")
  assert(host.restore(true, false, true) == "recover")
  assert(host.restore(true, true, true) == "exchange")
  return nil
end

return {cases = cases, transitions = transitions}
