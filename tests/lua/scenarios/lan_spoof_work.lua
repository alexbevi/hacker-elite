-- SPDX-License-Identifier: GPL-3.0-or-later

local function partial()
  assert(host.phase() == "scanning")
  assert(host.completed() == (host.replacement() and 30 or 60),
    "A dial changed the admitted work or used the wrong progression policy")
  return nil
end

local function finished()
  assert(host.phase() == "finished")
  assert(host.completed() == (host.replacement() and 35 or 70),
    "Spoof did not finish with the selected work and captured difficulty")
  return nil
end

return { partial = partial, finished = finished }
