-- SPDX-License-Identifier: GPL-3.0-or-later

local contextual_targets = { "task", "launcher", "gateway", "inspection", "pane", "expanded-map", "lan-overlay", "page" }

local function shortcut(shift, control, alt)
  if shift then
    if control then
      return alt and "quicksaves" or "cpu"
    end
    return alt and "layers" or "header"
  end
  if control then
    return alt and "toolbar" or "compact-map"
  end
  if alt then
    return "notices"
  end
end

local function select_target(shift, control, alt, ...)
  local available = {}
  for _, target in ipairs({ ... }) do
    available[target] = true
  end

  local target = shortcut(shift, control, alt)
  if target then
    return available[target] and target or ""
  end
  for _, candidate in ipairs(contextual_targets) do
    if available[candidate] then
      return candidate
    end
  end
  return ""
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = select_target }
