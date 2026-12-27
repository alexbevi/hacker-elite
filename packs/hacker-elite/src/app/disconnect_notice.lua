-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(source)
  assert(source == "manual" or source == "remote", "Unknown disconnect source")
  return "gateway.disconnected"
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
