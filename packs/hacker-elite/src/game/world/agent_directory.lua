-- SPDX-License-Identifier: GPL-3.0-or-later

local part_count = 10
local marker = "Uplink_Agent_Data"

local function has_marker(title)
  for i = 1, #title - #marker + 1 do
    if string.sub(title, i, i + #marker - 1) == marker then return true end
  end
  return false
end

local function skip(title, start, space)
  for i = start, #title do
    local byte = string.byte(title, i)
    local whitespace = byte == 32 or (byte >= 9 and byte <= 13)
    if whitespace ~= space then return i end
  end
  return #title + 1
end

local function part_number(title)
  if not has_marker(title) then return nil end
  local cursor = skip(title, 1, true)
  cursor = skip(title, cursor, false)
  cursor = skip(title, cursor, true)
  local sign = string.byte(title, cursor)
  if sign == 43 or sign == 45 then cursor = cursor + 1 end
  local part, found = 0, false
  for i = cursor, #title do
    local digit = string.byte(title, i) - 48
    if digit < 0 or digit > 9 then break end
    found = true
    part = part * 10 + digit
    if part >= part_count then return nil end
  end
  if found and (sign ~= 45 or part == 0) then return part end
end

local function fragments(count)
  local parts = {}
  for slot = 1, count do
    local part = part_number(host.file_title(slot))
    if part then
      parts[part] = host.file_encrypted(slot) and "encrypted" or "readable"
    end
  end
  return parts
end

local function ahead(a, b)
  if a.handle == b.handle then return a.index > b.index end
  local length = math.min(#a.handle, #b.handle)
  for i = 1, length do
    local left, right = string.byte(a.handle, i), string.byte(b.handle, i)
    if left ~= right then return left < right end
  end
  return #a.handle < #b.handle
end

local function project(actor_count, file_count)
  local parts = fragments(file_count)
  local actors = {}
  for index = 1, actor_count do
    actors[index] = {index = index, handle = host.handle(index)}
  end
  table.sort(actors, ahead)

  for position, actor in ipairs(actors) do
    local part = (position - 1) * part_count // actor_count
    local visibility = not host.player(actor.index) and parts[part] or "concealed"
    host.row(actor.index, visibility)
  end
  return nil
end

return {project = project}
