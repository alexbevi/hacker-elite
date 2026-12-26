-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "listening"
end

local function handle(state, action)
  if action ~= "continue" then return "" end
  host.command("access", "")
  return state
end

local function compose(state, address, initial, count, selected, changed, site, name)
  assert(site == "bank" and initial and count == 0)
  local voice = "hacker-elite:remote.voice."
  host.gradient("recording", 60, 200, 240, 65, 0x201040, 0x201040, 0xe39c42, "wave", "")
  host.sample_plot(50, 40, 0.75, 0.25, 0.2, 0.0, 0.4, 0.5)
  host.plot_baseline(0)
  host.indicator("match", 160, 280, 170, 25, "continue", "",
                 voice .. "denied", "", voice .. "granted", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
