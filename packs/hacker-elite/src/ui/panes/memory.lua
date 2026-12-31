-- SPDX-License-Identifier: GPL-3.0-or-later
local pane = (...).inspection
local key = "hacker-elite:desktop.memory."
local rows, pitch, inset, alpha = 48, 10, 30, 217
local data, program = 1, 2
local styles = { [data] = "data", [program] = "program" }

local function style(id, r, g, b)
  host.strip_style(id, inset, r, g, b, 0.3, 0.3, 0.8, 0.6, 0.6, 0.8, alpha)
end

local function frame()
  pane.frame("memory_title", key, "memory_background", 533)
  host.field("memory_capacity", 728, 210, 289, 15, "value")
  host.list("memory_block ", 733, 237, 264, pitch, pitch, rows, "release")
  host.row_hover("hover")
  style("empty", 0.3, 0.3, 0.5)
  style("data", 0.2, 0.8, 0.2)
  style("program", 0.8, 0.2, 0.2)
  style("other", 0.4, 0.4, 0.4)
  host.scrollbar("memory_scroll", 1002, 237, rows * pitch, "scroll",
                 key .. "scroll.up", key .. "scroll.track", key .. "scroll.down")
end

local function block(slot, count)
  if slot >= count then
    host.strip("", 0, false, false)
    if slot == count * 5 then host.strip_text(key .. "ruined", 0, 291, 15, 8, 255) end
    return
  end

  local group = host.group(slot)
  local kind = group ~= 0 and host.file_type(group)
  local first = kind and host.group(slot - 1) ~= group
  local last = kind and host.group(slot + 1) ~= group
  host.strip(kind and (styles[kind] or "other") or "empty", group, first, last)
  host.integer_arg("slot", slot)
  host.strip_text(host.format(key .. "slot"), 0, inset, 15, 9, 255)
  if not first then return end

  host.string_arg("title", host.file_title(group))
  host.strip_text(host.format(key .. "file"), inset, 261, 15, 8, alpha)
  if kind == program then
    host.decimal_arg("version", slot + 1, "version")
    host.strip_text(host.format(key .. "version"), 241, 50, 15, 8, alpha)
  end
end

local function compose(_, _, initial, count, _, _, requested)
  if initial then frame() end
  local offset = math.max(0, math.min(requested, count - rows))
  host.range(count, offset)
  host.integer_arg("memory", count)
  host.caption("memory_capacity", host.format(key .. "capacity"), "", 0)
  for slot = offset, offset + rows - 1 do block(slot, count) end
  return "list"
end

local actions = { hover = "highlight", scroll = "scroll" }
local function handle(state, action, _, row, offset)
  if action == "release" then
    host.command("target", tostring(offset + row - 1))
    return state
  end
  if not actions[action] then return pane.handle(state, action) end
  host.command(actions[action], "")
  return state
end

return { open = pane.open, compose = compose, handle = handle }
