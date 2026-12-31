-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(_, _, transition)
  return transition == "world" and "keep" or "collapse"
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
