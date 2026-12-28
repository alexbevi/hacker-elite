-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:desktop-revelation-releases"
  host.test("batch", target, "")
  host.test("failed_registration", target, "")
  host.test("terminal", target, "")
  return nil
end

local function batch()
  host.expect_service("start_next", true)
  host.expect_service("start_next", true)
  assert(host.revelation_releases(2, false) == "handled")
  return nil
end

local function failed_registration()
  host.expect_service("start_next", true)
  host.expect_service("start_next", false)
  assert(host.revelation_releases(3, false) == "handled")
  return nil
end

local function terminal()
  assert(host.revelation_releases(2, true) == "handled")
  return nil
end

return {
  cases = cases,
  batch = batch,
  failed_registration = failed_registration,
  terminal = terminal,
}
