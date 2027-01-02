-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("boot_progress_selects_the_destination", "hacker-elite:session-destination", "")
  return nil
end

local function boot_progress_selects_the_destination()
  assert(host.decision_three_flags(false, false, false) == "boot:gateway.startup")
  assert(host.decision_three_flags(false, true, false) == "boot:gateway.startup")
  assert(host.decision_three_flags(true, true, false) == "desktop")
  assert(host.decision_three_flags(true, true, true) == "desktop")
  return nil
end

return {cases = cases, boot_progress_selects_the_destination = boot_progress_selects_the_destination}
