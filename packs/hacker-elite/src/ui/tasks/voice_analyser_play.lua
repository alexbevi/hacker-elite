-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
  return ""
end

local function handle(phase)
  return phase == "ready" and "show" or "hide"
end

return {open = empty, compose = empty, handle = handle}
