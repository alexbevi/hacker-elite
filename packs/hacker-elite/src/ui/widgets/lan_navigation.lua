-- SPDX-License-Identifier: GPL-3.0-or-later
local directions = {"left", "right", "up", "down"}
local pan = {
  ["pan-left"] = {-100, 0}, ["pan-right"] = {100, 0},
  ["pan-up"] = {0, -100}, ["pan-down"] = {0, 100},
}
local commands = {close = true, reset = true}

local function node_action(visibility, in_path)
  if visibility == 1 then return "inspect" end
  if visibility == 2 then return in_path and "select" or "extend" end
end

local function open_map(current, selected)
  local known = host.node_visibility(current) == 2
  host.open_map(current, known and current or selected, current, known and not host.node_in_path(current))
end

local function connect(current, selected)
  if selected == current then return end
  local index = host.path_index(selected, true)
  if index ~= 0 then host.connect_path(index) end
end

local function handle(state, action, full_size, ...)
  if action == "open-map" then
    open_map(...)
    return state
  end
  if action == "node" then
    local _, visibility, in_path = ...
    local command = node_action(visibility, in_path)
    if not command then return "" end
    host.command(command, "target")
    return state
  end

  local movement = pan[action]
  if movement and full_size then
    host.viewport(true, -1, movement[1], movement[2])
  elseif action == "connect" then
    connect(...)
  elseif action == "back" then
    local _, _, _, _, path_length = ...
    if path_length <= 1 then return "" end
    local keep = path_length - 1
    host.retract_path(keep, host.path_node(keep))
  elseif action == "full-size" or action == "fit-map" then
    local current = ...
    host.viewport(action == "full-size", current, 0, 0)
  elseif commands[action] then
    host.command(action, "")
  else
    return ""
  end
  return state
end

local function show_controls(full_size, has_hops, different_node)
  local function show(id, source)
    host.show("lan_" .. id, "lan_" .. (source or id), full_size, has_hops, different_node)
  end

  show("title")
  if has_hops then
    show("back")
    show("cancel")
  end
  if different_node then show("connect") end
  show("scale", full_size and "fit" or "scale")
  if full_size then
    for _, direction in ipairs(directions) do show("pan_" .. direction) end
  end
end

local function compose(prefix)
  local function button(id, key, x, y, width, height, action)
    host.text("lan_" .. id, prefix .. key, "center", x, y, width, height, action or key, "")
  end

  button("title", "title", 54, 81, 295, 26, "close")
  button("scale", "full-size", 355, 81, 102, 26)
  button("fit", "fit-map", 355, 81, 102, 26)
  button("back", "back", 57, 422, 121, 28)
  button("cancel", "reset", 188, 422, 121, 28)
  button("connect", "connect", 319, 422, 135, 28)
  for i, direction in ipairs(directions) do
    button("pan_" .. direction, "pan-" .. direction, 57 + (i - 1) * 102, 457, 90, 26)
  end

  local flags = {false, true}
  for _, full_size in ipairs(flags) do
    for _, has_hops in ipairs(flags) do
      for _, different_node in ipairs(flags) do
        show_controls(full_size, has_hops, different_node)
      end
    end
  end
end

return {compose = compose, handle = handle}
