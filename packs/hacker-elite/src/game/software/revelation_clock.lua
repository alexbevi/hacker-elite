-- SPDX-License-Identifier: GPL-3.0-or-later

local tick_modulus = 0x100000000
local milliseconds_per_second = 1000
local no_observation = -1
local start
local last_second

local function initialize(launch_sample)
  start = launch_sample >= 0 and launch_sample or nil
  last_second = nil
  return nil
end

local function sample(now)
  start = start or now
  local since_start = (now - start) % tick_modulus
  local elapsed = (since_start + start % milliseconds_per_second) // milliseconds_per_second
  if elapsed == last_second then return no_observation end
  last_second = elapsed
  return elapsed
end

return {initialize = initialize, sample = sample}
