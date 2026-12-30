-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(phase)
  host.waveform(phase)
  return phase == "granted" and "on" or "off"
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
