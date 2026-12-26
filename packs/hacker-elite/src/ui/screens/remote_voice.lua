-- SPDX-License-Identifier: GPL-3.0-or-later
local remote = (...).remote
local voice = remote.prefix .. "voice."

local function heading(site, name)
  if site ~= "computer" then return remote.title(site, name) end
  host.string_arg("computer", name)
  return host.format(voice .. "title")
end

local function sentence()
  local id, key = "voicescreen_sentence", voice .. "sentence"
  host.field(id, 185, 225, 250, 50, "clipped-body")
  host.caption(id, key, voice .. "blank", host.measure_caption(id, key) * 50)
end

local function result(key)
  local label = voice .. key
  if host.measured(label) then return label, "" end
  return label, "access" .. key .. ".tif"
end

local function open()
  return "analysis"
end

local function handle(state, action, running, phase)
  if action ~= "access" or phase ~= "granted" then return "" end
  host.command("access", "")
  return state
end

local function compose(state, address, initial, count, selected, changed, site, name)
  host.text("voicescreen_maintitle", heading(site, name), "title", 80, 60, 350, 25, "", "")
  host.text("voicescreen_subtitle", voice .. "subtitle", "subtitle", 80, 80, 350, 20, "", "")
  host.text("voicescreen_instructions", voice .. "instructions", "clipped-text", 50, 130, 400, 15, "", "")
  host.gradient("voicescreen_background", 50, 180, 380, 150, 0x08147c, 0x081400, 0x518ad7, "", "")
  host.gradient("voicescreen_analysis", 75, 225, 100, 50, 0x000000, 0x000000, 0xffffff, "", "")
  host.sample_plot(50, 40, 0.1, 0.1, 0.0, 0.0, 0.0, 1.0)
  host.plot_baseline(0)
  sentence()
  local denied, off = result("denied")
  local granted, on = result("granted")
  host.indicator("voicescreen_access", 300, 300, 100, 20, "access", "", denied, off, granted, on)
  return "form"
end

return { open = open, handle = handle, compose = compose }
