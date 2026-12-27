-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("default_landings", "hacker-elite:high-security-landing", "")
  return nil
end

local function default_landings()
  assert(host.step_text("handle", "mainframe", "main-menu") == "main-menu")
  assert(host.step_text("handle", "bank", "administration") == "administration")
  assert(host.step_text("handle", "lan-router", "resume-lan") == "resume-lan")
  return nil
end

return { cases = cases, default_landings = default_landings }
