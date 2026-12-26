-- SPDX-License-Identifier: GPL-3.0-or-later

local max_milliseconds = 0x7fffffff

local function predict(cursor, remaining)
  assert(remaining <= max_milliseconds // 1000, "Trace Tracker prediction exceeds native millisecond range")
  local prediction = host.clock() + remaining * 1000
  host.prediction(cursor, prediction)
  return prediction
end

local function schedule(prediction)
  local remaining = prediction - host.clock()
  assert(remaining >= -max_milliseconds - 1 and remaining <= max_milliseconds,
    "Trace Tracker beep interval exceeds native range")
  -- Lua floor division needs an explicit sign for native truncation toward zero.
  local interval = remaining < 0 and -((-remaining) // 20) or remaining // 20
  host.schedule(host.clock() + interval, interval)
end

local function refresh_caption(version, cursor, size, remaining, prediction)
  local phase, value, estimate = "seconds", remaining, 0
  if version == 1 then
    phase, value = cursor < size - 2 and "progress" or "imminent", 0
  elseif version == 2 then
    phase, value = "percentage", 100 * cursor // (size - 1)
  elseif version == 4 then
    phase, estimate = "estimate", math.max(0, (prediction - host.clock()) // 1000)
  end
  host.caption(phase, value, estimate, host.clock())
end

local function observe(version, active, cursor, size, remaining, audio, previous, prediction, next_beep, last_caption)
  if not active then
    host.caption("none", 0, 0, -1)
    return false
  end
  if cursor ~= previous then
    prediction = predict(cursor, remaining)
  end
  local due = next_beep <= host.clock()
  if due then
    schedule(prediction)
  end
  if cursor == size - 1 then
    host.caption("traced", 0, 0, -1)
  elseif cursor == 0 then
    host.caption("begun", 0, 0, -1)
  elseif host.clock() - last_caption >= 500 then
    refresh_caption(version, cursor, size, remaining, prediction)
  end
  return due and audio
end

return {observe = observe}
