-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("capabilities", "hacker-elite:session.opening-mode", "")
  return nil
end

local function capabilities()
  assert(host.mode(true, true) == "warm-up")
  assert(host.mode(true, false) == "date-only")
  assert(host.mode(false, true) == "date-only")
  assert(host.mode(false, false) == "date-only")
  return nil
end

return {cases = cases, capabilities = capabilities}
