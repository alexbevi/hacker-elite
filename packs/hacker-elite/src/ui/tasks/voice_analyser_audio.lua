-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(voice)
  host.play("analyser/verifyme" .. voice .. ".wav", 100)
  return ""
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
