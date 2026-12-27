-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(site, _)
  return site .. ".challenges"
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
