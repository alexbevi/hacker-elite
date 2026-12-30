-- SPDX-License-Identifier: GPL-3.0-or-later
local navigation = (...).lan_navigation
local prefix = "hacker-elite:public-service.lan-router.view."

local function map()
  host.frame_nodes(0)
  host.region("node", 0, 0, 85, 27, "", "")
  host.region("overview", 48, 75, 415, 386, "", "")
  host.region("full", 48, 75, 415, 417, "", "")
  host.region("fitted", 61, 125, 388, 238, "", "")
  host.region("viewport", 54, 125, 403, 243, "", "")
end

local function pursuit()
  for _, phase in ipairs({"alert", "following", "caught"}) do
    host.text(phase, prefix .. "pursuit-" .. phase, "center", 54, 107, 403, 18, "", "")
    host.pursuit_text(phase, "lan_pursuit_status", phase)
  end
end

local function heading(label, subnet)
  if not subnet then return label end
  host.text_arg("kind", label)
  return host.format(prefix .. "subnet-preview")
end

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
  local function node(id, key)
    host.text(id, prefix .. key, "center", 0, 0, 85, 27, "", "")
  end

  map()
  pursuit()
  navigation.compose(prefix)
  node("unknown", "unknown")
  host.node_caption(0, 1, 0, "unknown")
  local relationships = bridge and {"lock-a", "lock-b", "lock-both"} or {}
  for slots, id in ipairs(relationships) do
    node(id, "bridge-" .. id)
    host.node_caption(0, 0, slots, id)
    host.node_caption(0, 1, slots, id)
  end
  for i = 1, count do
    local kind = host.value(i, "kind", 0)
    local title = heading(prefix .. kind, host.number(i, "subnet") == 1)
    local label = "node " .. i
    node(label, kind)
    host.node_caption(i, 2, 0, label)
    for slots, id in ipairs(relationships) do
      host.node_caption(i, 2, slots, id)
    end
    host.text("heading " .. i, title, "center", 54, 370, 403, 19, "", "")
    host.text("detail " .. i, prefix .. "detail." .. kind, "clipped-body", 54, 389, 403, 30, "", "")
    host.reveal(2000)
    host.preview_text(i, "lan_node_preview", "heading " .. i)
    host.preview_text(i, "lan_node_detail", "detail " .. i)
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

return {open = function() return "preview" end, handle = navigation.handle, compose = compose}
