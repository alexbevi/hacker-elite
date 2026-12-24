-- SPDX-License-Identifier: GPL-3.0-or-later

local fine = 20
local day = 24 * 60 * 60

local function initialize(now, new_world)
  return new_world and now or now + day
end

local function check(now)
  local i = 0
  while i < host.mission_count() do
    if host.mission_type(i) == fine and now > host.due(i) then
      host.fail(i)
    else
      i = i + 1
    end
  end
  return nil
end

local function next_deadline(previous, initial)
  if initial then return previous end
  return previous + day
end

return { initialize = initialize, check = check, next_deadline = next_deadline }
