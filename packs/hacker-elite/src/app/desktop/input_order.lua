-- SPDX-License-Identifier: GPL-3.0-or-later

local early_prefix = {
  "development-shortcut", "remote-simulation", "secondary-release", "captured-pointer",
  "revelation-tracker", "notification-pane", "software-launcher", "memory-pane",
}
local followup_tail = "consume-actions revelation-release report-errors task-views"

local defaults = {
  preparation = "hud-header decypher-panels voice-analysers notifications compact-map public-service "
    .. "lan-navigation expanded-map links-page local-pane software-launcher gateway-layout file-tools",
  early = table.concat(early_prefix, " ") .. " file-tool ip-lookup remote-page composer-edit public-form "
    .. "computer-menu public-service password composer-enter",
  fallback = "form controls",
  followup = "tutorial-pointer composer-focus " .. followup_tail,
}

local function order(phase)
  local handlers = defaults[phase]
  assert(handlers, "Unknown Desktop input phase")
  return handlers
end

local function complete(phase, ...)
  local handlers, present = {...}, {}
  for _, handler in ipairs(handlers) do
    present[handler] = true
  end

  if phase == "early" then
    local index = 1
    for _, handler in ipairs(early_prefix) do
      if handlers[index] == handler then
        index = index + 1
      elseif not present[handler] then
        table.insert(handlers, index, handler)
        index = index + 1
      end
    end
    return table.concat(handlers, " ")
  end
  if phase == "followup" and #handlers == 2 and present["tutorial-pointer"] and present["composer-focus"] then
    return table.concat(handlers, " ") .. " " .. followup_tail
  end
  return table.concat(handlers, " ")
end

return {order = order, complete = complete}
