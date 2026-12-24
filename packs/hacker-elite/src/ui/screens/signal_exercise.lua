-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:public-service.protovision.simulation."
local control = "protovision_simulation_"
local nodes = {
  { label = "A", x = 192, y = 260 }, { label = "B", x = 390, y = 226 },
  { label = "C", x = 650, y = 226 }, { label = "D", x = 808, y = 260 },
  { label = "E", x = 192, y = 460 }, { label = "F", x = 390, y = 500 },
  { label = "G", x = 650, y = 500 }, { label = "H", x = 808, y = 460 },
}

local function open()
  return "exercise"
end

local function handle(state, action)
  if action == "close" then
    host.command("close", "")
    return state
  end
  local node = nodes[tonumber(action)]
  if not node then return "" end
  host.expand_outline(node.x, node.y, 54, 38, 119, 103, 0x72dbb0, 1200)
  host.play("zap.wav", 25)
  return state
end

local function grid()
  host.region(control .. "panel", 0, 0, 1024, 768, "", "")
  host.underlay(0, 0, 1024, 768, 13, 21, 27)
  host.underlay(64, 153, 896, 439, 43, 65, 71)
  host.underlay(65, 154, 894, 437, 21, 36, 43)
  for x = 120, 959, 56 do host.underlay(x, 154, 1, 438, 43, 65, 71) end
  for y = 208, 591, 55 do host.underlay(65, y, 895, 1, 43, 65, 71) end
end

local function draw_node(index, node)
  host.segment(512, 370, node.x, node.y, 0x417174)
  host.string_arg("node", node.label)
  host.text(control .. "node " .. (index - 1), host.format(prefix .. "node"), "button",
            node.x - 26, node.y - 18, 52, 36, tostring(index), "")
end

local function compose()
  host.use_measured()
  grid()
  host.text(control .. "title", prefix .. "title", "title", 64, 48, 896, 30, "", "")
  host.text(control .. "instructions", prefix .. "instructions", "body", 64, 92, 896, 45, "", "")
  for index, node in ipairs(nodes) do draw_node(index, node) end
  host.text(control .. "close", prefix .. "close", "button", 766, 634, 194, 36, "close", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
