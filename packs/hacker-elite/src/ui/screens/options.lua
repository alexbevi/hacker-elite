-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:options."
local fonts = { "small", "standard", "large" }
local fields = { "resolution", "font-size", "button-animation", "music-enabled", "sound-enabled" }

local function draft(resolution, font, animation, music, sound, count)
  return {
    resolution = resolution,
    ["font-size"] = font,
    ["button-animation"] = animation,
    ["music-enabled"] = music,
    ["sound-enabled"] = sound,
    sizes = { resolution = count, ["font-size"] = #fonts },
  }
end

local function choice(values, action)
  if action == "return" or action == "apply" then return "apply", "" end
  if action == "escape" or action == "cancel" then return "cancel", "" end
  if type(values[action]) == "boolean" then return action, tostring(not values[action]) end

  for field, count in pairs(values.sizes) do
    local step
    if action == field .. ".previous" then step = -1 end
    if action == field .. ".next" then step = 1 end
    if step then return field, tostring((values[field] + step) % count) end
  end
end

local function button(id, label, x, y, width, action)
  host.text("options." .. id, label, "button", x, y, width, 15, action or "", "")
end

local function caption(field, value)
  if field == "resolution" then
    host.string_arg("width", tostring(host.coordinate(value, "x")))
    host.string_arg("height", tostring(host.coordinate(value, "y")))
    return host.format(prefix .. "resolution-value")
  end
  if field == "font-size" then return prefix .. fonts[value + 1] end
  return prefix .. (value and "on" or "off")
end

local function row(field, y, values)
  host.text("options." .. field .. ".label", prefix .. field, "subtitle", 280, y, 225, 15, "", "")
  local label = caption(field, values[field])
  if values.sizes[field] then
    button(field .. ".previous", prefix .. "previous", 526, y, 24, field .. ".previous")
    button(field, label, 552, y, 144)
    button(field .. ".next", prefix .. "next", 698, y, 24, field .. ".next")
  else
    button(field, label, 552, y, 144, field)
  end
end

local function open()
  return "settings"
end

local function handle(state, action, ...)
  local field, value = choice(draft(...), action)
  if field then host.command(field, value) end
  return state
end

local function compose(state, address, initial, count, selected, changed, ...)
  local values = draft(...)
  host.shape("options.panel", "panel", 258, 260, 508, 248, "", "")
  button("title", prefix .. "title", 261, 263, 502)
  for i, field in ipairs(fields) do
    row(field, 299 + (i - 1) * 33, values)
  end
  button("cancel", prefix .. "cancel", 261, 490, 250, "cancel")
  button("apply", prefix .. "apply", 513, 490, 250, "apply")
  return "form"
end

return { open = open, compose = compose, handle = handle }
