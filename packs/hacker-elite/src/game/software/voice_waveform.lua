-- SPDX-License-Identifier: GPL-3.0-or-later

local densities = {
  awaiting = 10,
  recording = 40,
  analysing = 10,
  ready = 10,
  playing = 40,
  granted = 10,
  denied = 10,
  ["download-start"] = 0,
  downloading = 0,
  stored = 0,
}

local function observe(phase, now, previous, count)
  if phase == "initial" then
    for index = 1, count do
      host.sample(index, host.draw(39))
    end
    return true
  end
  if now <= previous + 75 then
    return false
  end

  local density = assert(densities[phase], "Unknown voice waveform phase")
  local drop = density // 4
  local maximum = math.max(0, density // 2 - 1)
  for index = 1, count do
    local height = host.height(index) - drop + host.draw(maximum)
    host.sample(index, math.min(density, math.max(0, height)))
  end
  return true
end

return {observe = observe}
