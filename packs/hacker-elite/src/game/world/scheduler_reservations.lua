-- SPDX-License-Identifier: GPL-3.0-or-later

local function reserve()
  host.ordinary_capacity(256)
  host.reserve_event("hacker-elite", "recent-hack-check")
  host.reserve_event("hacker-elite", "membership-fee")
  host.reserve_event("hacker-elite", "company-growth")
  host.reserve_event("hacker-elite", "plot-scene")
  return nil
end

return { reserve = reserve }
