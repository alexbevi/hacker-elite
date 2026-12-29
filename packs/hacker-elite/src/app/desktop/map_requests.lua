-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(source, overlay)
  if (source == "compact" or source == "expanded") and source == overlay then return "deliver" end
  return ""
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
