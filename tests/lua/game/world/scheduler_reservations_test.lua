-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("default_reservations", "hacker-elite:world.scheduler-reservations", "")
  return nil
end

local function default_reservations()
  host.expect_integer("ordinary_capacity", 256)
  for _, event in ipairs({"recent-hack-check", "membership-fee", "company-growth", "plot-scene"}) do
    host.expect_strings("reserve_event", "hacker-elite", event)
  end
  return host.reserve()
end

return { cases = cases, default_reservations = default_reservations }
