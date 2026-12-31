-- SPDX-License-Identifier: GPL-3.0-or-later

local function reload(instance)
  local suffix = " " .. instance
  local display, close = "tracetracker_display" .. suffix, "tracetracker_close" .. suffix
  local audio = "tracetracker_audio " .. instance
  assert(host.bounds(display, "x") == 909 and host.bounds(display, "y") == 753)
  local original, retired = host.control(display), host.control(close)
  local caption = host.caption(display)
  local cpu = host.control("svb_priority 0")
  host.mouse(close, true)
  host.select_manifest("trace-reload", "moved")
  host.key("F5", false)
  assert(host.diagnostic() == "" and host.control(display) ~= original)
  assert(host.bounds(display, "x") == 869 and host.bounds(display, "y") == 740)
  assert(host.caption(display) == caption and host.control("svb_priority 0") == cpu)
  assert(host.sound_events("sounds/trace-reload.wav") == "cache")
  local function highlight()
    local pixel = host.rgb(host.bounds(display, "x") + 2, host.bounds(display, "y") + 2)
    return (pixel >> 16) & 255
  end
  local level = highlight()
  assert(level >= 152 and level <= 154, "Reload ignored the registered steady highlight")
  host.mouse(close, false)
  host.activate_retired(retired)
  assert(not host.audio_enabled(), "Reload lost the legacy mute action")
  local function click_audio()
    host.mouse(audio, true)
    host.mouse(audio, false)
  end
  click_audio()
  assert(host.audio_enabled())
  click_audio()
  assert(not host.audio_enabled())

  local accepted = host.control(display)
  host.select_manifest("trace-reload", "invalid-signal")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Task panel signal level is out of range"))
  host.dismiss()
  assert(host.control(display) == accepted and highlight() == level)

  host.mouse(close, true)
  host.select_manifest("trace-reload", "rejected")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "missing-tracker-reload.tif"))
  assert(host.control(display) == accepted and host.caption(display) == caption)
  host.mouse(close, false)
  host.dismiss()
  return nil
end

local function retire(instance)
  local suffix = " " .. instance
  local close, audio = "tracetracker_close" .. suffix, "tracetracker_audio" .. suffix
  local retired = host.control(audio)
  host.mouse(close, true)
  host.mouse(close, false)
  host.advance(1)
  assert(not host.exists(close) and not host.exists(audio))
  assert(not host.exists("tracetracker_display" .. suffix) and not host.exists("svb_priority 0"))
  host.activate_retired(retired)
  host.advance(1)
  assert(not host.modal() and host.diagnostic() == "")
  return nil
end

return {reload = reload, retire = retire}
