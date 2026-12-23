-- SPDX-License-Identifier: GPL-3.0-or-later

local function opening_date()
  return host.date(2010, 2, 24, 0, 0, 0)
end

local function opening()
  host.opening_rank(0)
  return opening_date()
end

local function scaled_draw(bound)
  return (host.random(0, 0x7fffffff) * bound) >> 31
end

local function advance(date)
  local hours = scaled_draw(12) - 6
  local minutes = scaled_draw(60)
  return date + 86400 + hours * 3600 + minutes * 60
end

local function choose()
  local date = opening_date()
  local target = host.date(2010, 3, 24, 0, 0, 0)
  repeat
    date = advance(date)
  until date >= target
  return date
end

local function warm_up(date)
  local target = host.date(2010, 3, 24, 0, 0, 0)
  -- The retail opening's first world update advances past the midnight deadlines.
  date = date + 1
  repeat
    date = advance(host.world_update(date))
    if scaled_draw(5) == 0 then host.starter(date, false) end
    if scaled_draw(5) == 0 then host.starter(date, true) end
  until date >= target
  return date
end

return { choose = choose, opening = opening, warm_up = warm_up }
