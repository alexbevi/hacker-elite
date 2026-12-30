-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:public-service.lan-router.view."

local palette = {
  ["partial-link"] = 0x74808a,
  ["discovered-link"] = 0x7b949f,
  ["staged-link"] = 0x5cd394,
  ["followed-link"] = 0xe14b3b,
  administrator = 0xe14b3b,
  related = 0xf5b142,
  subnet = 0x65c8f1,
}

local function node_styles()
  local flags = {false, true}
  for _, selected in ipairs(flags) do
    for _, staged in ipairs(flags) do
      local background = selected and "pressed" or staged and "highlighted" or "normal"
      host.node_background(selected, staged, background)
    end
  end
  for _, administrator in ipairs(flags) do
    for _, related in ipairs(flags) do
      for _, subnet in ipairs(flags) do
        if administrator or related or subnet then
          local outline = administrator and "administrator" or related and "related" or ""
          local underline = subnet and "subnet" or ""
          host.node_markers(administrator, related, subnet, outline, underline)
        end
      end
    end
  end
end

local function wire_styles()
  for _, anchored in ipairs({false, true}) do
    host.wire_style(false, anchored, false, false, "", "partial-link")
    for _, role in ipairs({"discovered-link", "staged-link", "followed-link"}) do
      host.wire_style(true, anchored, role ~= "discovered-link", role == "followed-link",
                      role, anchored and role or "")
    end
  end
end

local function compose(state, address, initial, count, selected, changed, bridge)
  assert((count == 2 or count == 3) and not bridge)
  local width, height = 89, 31
  host.frame_nodes(0)
  host.region("node", 0, 0, width, height, "", "")
  host.region("overview", 58, 75, 425, 386, "", "")
  host.region("full", 58, 75, 425, 420, "", "")
  host.region("fitted", 71, 127, 392, 242, "", "")
  host.region("viewport", 72, 129, 399, 243, "", "")
  host.text("alert", prefix .. "pursuit-alert", "center", 72, 110, 399, 18, "", "")
  host.text("following", prefix .. "receiver", "center", 72, 110, 399, 18, "", "")
  host.text("caught", prefix .. "pursuit-caught", "center", 72, 110, 399, 18, "", "")
  for _, phase in ipairs({"alert", "following", "caught"}) do
    host.pursuit_text(phase, "lan_pursuit_status", phase)
  end
  host.text("unknown", prefix .. "unknown", "center", 0, 0, width, height, "", "")
  host.node_caption(0, 1, 0, "unknown")
  for i = 1, count do
    local kind = host.value(i, "kind", 0)
    assert(host.number(i, "subnet") == 0)
    host.text("node " .. i, prefix .. "terminal", "center", 0, 0, width, height, "", "")
    host.node_caption(i, 2, 0, "node " .. i)
    host.text("heading " .. i, prefix .. "receiver", "center", 64, 370, 393, 19, "", "")
    host.text("detail " .. i, prefix .. "detail." .. kind, "clipped-body", 64, 389, 393, 30, "", "")
    host.reveal(1000)
    host.preview_text(i, "lan_node_preview", "heading " .. i)
    host.preview_text(i, "lan_node_detail", "detail " .. i)
  end
  local function button(id, key, x, y, action)
    host.text("lan_" .. id, prefix .. key, "center", x, y, 90, 26, action or key, "")
  end
  button("title", "title", 68, 81, "close")
  button("scale", "full-size", 330, 81)
  button("fit", "fit-map", 342, 81)
  button("back", "reset", 57, 422, "restart")
  button("cancel", "back", 188, 422)
  button("join", "connect", 319, 422)
  button("retry", "reset", 57, 422, "restart")
  button("pan_left", "pan-left", 64, 457)
  button("pan_right", "pan-right", 164, 457)
  local flags = {false, true}
  for _, full in ipairs(flags) do
    for _, hops in ipairs(flags) do
      for _, other in ipairs(flags) do
        local function show(id, source)
          host.show("lan_" .. id, "lan_" .. (source or id), full, hops, other)
        end
        show("title")
        show("scale", full and "fit" or "scale")
        if hops then
          show("back")
          show("cancel")
        else
          show("retry")
        end
        if full then
          show("pan_left")
          show("pan_right")
        else
          show("join")
        end
      end
    end
  end
  for _, layer in ipairs({"panel", "pursuit", "links", "nodes", "preview", "controls"}) do
    host.layer(layer)
  end
  node_styles()
  wire_styles()
  for _, layer in ipairs({"background", "caption", "markers"}) do
    host.node_layer(layer)
  end
  for role, color in pairs(palette) do host.ink(role, color) end
  return "form"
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
    local kind, visibility, in_path = ...
    if visibility == 1 then return "" end
    local selects = not full_size or kind ~= "hub"
    host.node_edit(selects, selects and not in_path, false, 0, 0)
  elseif action == "restart" then
    local _, _, _, _, path_length = ...
    if path_length > 1 then host.reset_path() end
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
  elseif full_size and action == "pan-left" then
    host.viewport(true, -1, -25, 0)
  elseif full_size and action == "pan-right" then
    host.viewport(true, -1, 25, 0)
  elseif action == "close" then
    host.close_map()
  end
  return state
end

return {open = function() return "preview" end, handle = handle, compose = compose}
