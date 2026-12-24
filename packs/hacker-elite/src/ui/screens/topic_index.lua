-- SPDX-License-Identifier: GPL-3.0-or-later
local menu = (...).menu
local service_message = (...).service_message
local topics = (...).service_topics.rows

local function open()
  return "index"
end

local function handle(state, action, running, site)
  for _, topic in ipairs(topics[site] or {}) do
    if topic == action then
      host.command("topic", topic)
      return state
    end
  end
  return ""
end

local function compose(state, address, initial, count, selected, changed, site, owner, enabled)
  local rows = assert(topics[site])
  local title, prefix = service_message.title(site, owner)
  host.use_measured()
  menu.heading(title, prefix .. "menu.subtitle")

  local interval = 1000 // #rows
  for i, topic in ipairs(rows) do
    local style = enabled and "option-button" or "dimmed-option-button"
    local y = 121 + 36 * (i - 1)
    host.text(site .. "_topic " .. topic, prefix .. "topic." .. topic .. ".title",
              style, 70, y, 345, 27, enabled and topic or "", "")
    host.slide(-310, y, i * interval)
  end
  return "form"
end

return { open = open, handle = handle, compose = compose }
