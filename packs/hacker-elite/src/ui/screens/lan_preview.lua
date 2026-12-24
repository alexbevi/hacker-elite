-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:public-service.lan-router.view."

local function map()
  host.region("overview", 48, 75, 415, 386, "", "")
  host.region("full", 48, 75, 415, 417, "", "")
  host.region("fitted", 61, 125, 388, 238, "", "")
  host.region("viewport", 54, 125, 403, 243, "", "")
end

local function pursuit()
  for _, phase in ipairs({"alert", "following", "caught"}) do
    host.text(phase, prefix .. "pursuit-" .. phase, "center", 54, 107, 403, 18, "", "")
  end
end

local function navigation()
  local function button(id, key, x, y, width, height, action)
    host.text("lan_" .. id, prefix .. key, "center", x, y, width, height, action or key, "")
  end

  button("title", "title", 54, 81, 295, 26, "close")
  button("scale", "full-size", 355, 81, 102, 26)
  button("fit", "fit-map", 355, 81, 102, 26)
  button("back", "back", 57, 422, 121, 28)
  button("cancel", "reset", 188, 422, 121, 28)
  button("connect", "connect", 319, 422, 135, 28)
  for i, direction in ipairs({"left", "right", "up", "down"}) do
    button("pan_" .. direction, "pan-" .. direction, 57 + (i - 1) * 102, 457, 90, 26)
  end
end

local commands = {close = true, back = true, reset = true, connect = true,
                  ["full-size"] = true, ["fit-map"] = true}
local pan = {
  ["pan-left"] = {"pan-x", "-100"}, ["pan-right"] = {"pan-x", "100"},
  ["pan-up"] = {"pan-y", "-100"}, ["pan-down"] = {"pan-y", "100"},
}

local function handle(state, action, full_size)
  local movement = pan[action]
  if movement and full_size then
    host.command(movement[1], movement[2])
  elseif commands[action] then
    host.command(action, "")
  else
    return ""
  end
  return state
end

local function heading(label, subnet)
  if not subnet then return label end
  host.text_arg("kind", label)
  return host.format(prefix .. "subnet-preview")
end

local function compose(state, address, initial, count, selected, changed, bridge)
  local function node(id, key)
    host.text(id, prefix .. key, "center", 0, 0, 85, 27, "", "")
  end

  map()
  pursuit()
  navigation()
  node("unknown", "unknown")
  if bridge then
    node("lock-a", "bridge-lock-a")
    node("lock-b", "bridge-lock-b")
    node("lock-both", "bridge-lock-both")
  end
  for i = 1, count do
    local kind = host.value(i, "kind", 0)
    local title = heading(prefix .. kind, host.number(i, "subnet") == 1)
    node("node " .. i, kind)
    host.text("heading " .. i, title, "center", 54, 370, 403, 19, "", "")
    host.text("detail " .. i, prefix .. "detail." .. kind, "clipped-body", 54, 389, 403, 30, "", "")
    host.reveal(2000)
  end
  return "form"
end

return {open = function() return "preview" end, handle = handle, compose = compose}
