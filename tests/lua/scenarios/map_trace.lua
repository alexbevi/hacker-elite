-- SPDX-License-Identifier: GPL-3.0-or-later
local white, red = 0xffffff, 0xff0000

local function start()
  host.connect(true)
  host.request_trace()
  assert(host.cursor() == 0)
end

local function advance()
  host.advance()
  assert(host.cursor() == 1)
end

local function compare(before, after, x, first, last)
  local colored = 0
  for y = first, last do
    local original = host.pixel(before, x, y)
    if original == white then colored = colored + 1 end
    assert(host.pixel(after, x, y) == (original == white and red or original), "Stipple changed at " .. y)
  end
  assert(colored > 0, "Missing route segment")
end

local function run()
  start()
  advance()
  local small, large = host.capture(false), host.capture(true)
  assert(host.pixel(small, 824, 102) == white, "Trace visible before purchase")

  host.connect(false)
  host.purchase("hud-mapshowtrace")
  start()
  assert(host.pixel(host.capture(false), 824, 102) == white, "Destination changed at cursor zero")
  advance()
  local tracedSmall, tracedLarge = host.capture(false), host.capture(true)
  assert(host.pixel(tracedSmall, 824, 52) == white and host.pixel(tracedSmall, 824, 102) == red)
  compare(small, tracedSmall, 824, 59, 94)
  compare(large, tracedLarge, 352, 230, 354)
  assert(host.pixel(large, 349, 376) == host.pixel(tracedLarge, 349, 376), "Trace recolored a location")

  host.save()
  host.connect(false)
  assert(host.cursor() == -1 and host.pixel(host.capture(false), 824, 102) ~= red)
  return nil
end

local function restored()
  assert(host.cursor() == -1, "Restore revived a transient trace")
  start()
  assert(host.pixel(host.capture(false), 824, 102) == white)
  advance()
  assert(host.pixel(host.capture(false), 824, 102) == red, "Purchased upgrade lost on restore")
  local large = host.capture(true)
  local colored = false
  for y = 230, 244 do
    if host.pixel(large, 352, y) == red then colored = true end
  end
  assert(colored, "Restored expanded map lost the trace")
  return nil
end

local function account_poll()
  host.set_access(false)
  host.tick(4999)
  assert(host.access_outline(true))
  host.pause(true)
  host.tick(5000)
  assert(host.access_outline(true))
  host.pause(false)
  host.tick(5000)
  assert(not host.access_outline(true) and host.access_outline(false))

  return nil
end

return { run = run, restored = restored, account_poll = account_poll }
