-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
  return ""
end

local function handle()
  return "close title play status waveform"
end

return {open = empty, compose = empty, handle = handle}
