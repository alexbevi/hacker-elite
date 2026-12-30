-- SPDX-License-Identifier: GPL-3.0-or-later

local function partial()
  assert(host.phase() == "scanning" and host.completed() == 90,
    "The dial changed the pending Force work")
  return nil
end

local function finished()
  assert(host.phase() == "finished" and host.completed() == 100)
  assert(host.required() == (host.replacement() and 120 or 100))
  local bar = "lanforce_progress " .. host.instance()
  assert(host.caption(bar) == "Lock opened")
  assert(host.bounds(bar, "w") == (host.replacement() and 100 or 120))
  return nil
end

return { partial = partial, finished = finished }
