-- SPDX-License-Identifier: GPL-3.0-or-later

local ui = "hacker-elite:log-modifier.ui.editor."
local fields = {"panel", "from", "data", "type", "submit"}

local function empty()
  return ""
end

local function label(key, x, baseline, width)
  host.text(key, x, baseline - 13, width, 18, 13)
end

local function compose(destination, typeKey, submitKey)
  for _, field in ipairs(fields) do
    host.fill(field)
  end

  label(ui .. "from", 12, 25, 66)
  label(ui .. (destination and "to" or "data"), 12, 51, 66)
  label(ui .. "type", 12, 77, 66)
  label(typeKey, 87, 77, 169)
  label(submitKey, 182, 105, 75)
  host.editable_text()
  return "editor"
end

return {open = empty, handle = empty, compose = compose}
