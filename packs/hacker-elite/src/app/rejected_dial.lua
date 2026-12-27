-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(outcome)
  assert(outcome == "offline" or outcome == "private", "Unknown rejected dial outcome")
  return "gateway.connection-failure"
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
