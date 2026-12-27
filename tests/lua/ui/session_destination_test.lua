-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("boot_progress_selects_the_destination", "hacker-elite:session-destination", "")
  return nil
end

local function boot_progress_selects_the_destination()
  assert(host.session_destination(false, false, false) == "boot")
  assert(host.session_destination(false, true, false) == "boot")
  assert(host.session_destination(true, true, false) == "desktop")
  assert(host.session_destination(true, true, true) == "desktop")
  return nil
end

return {cases = cases, boot_progress_selects_the_destination = boot_progress_selects_the_destination}
