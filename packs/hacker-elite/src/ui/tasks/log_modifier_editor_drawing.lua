-- SPDX-License-Identifier: GPL-3.0-or-later

local fields = {"panel", "from", "data", "type", "submit"}

local function empty()
  return ""
end

local function compose(destination)
  for _, field in ipairs(fields) do
    host.fill(field)
  end

  host.label("from")
  host.label(destination and "to" or "details")
  host.label("type")
  host.label("type-value")
  host.label("submit")
  host.editable_text()
  return "editor"
end

return {open = empty, handle = empty, compose = compose}
