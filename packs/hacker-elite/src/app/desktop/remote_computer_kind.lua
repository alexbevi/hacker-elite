-- SPDX-License-Identifier: GPL-3.0-or-later

local layout_and_bank = {"lan-main-server", "files", "plot-personal", "bank"}
local initialized = {"internal", "test", "stock-market"}
local ordinary = {"criminal", "academic", "social-security", "mainframe", "company", "internal", "test"}

local function first(available, order)
  for _, kind in ipairs(order) do
    if available[kind] then return kind end
  end
end

local function handle(role, ...)
  local available = {}
  for i = 1, select("#", ...) do
    available[select(i, ...)] = true
  end
  return first(available, layout_and_bank)
    or first(available, role == "initialized" and initialized or ordinary)
    or ""
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
