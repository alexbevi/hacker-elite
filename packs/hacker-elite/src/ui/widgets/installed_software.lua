-- SPDX-License-Identifier: GPL-3.0-or-later
local inventory = {}

local function programs(count, visit)
  for i = 1, count do
    if host.file_type(i) == 2 then visit(i) end
  end
end

function inventory.available(count)
  local result = {}
  programs(count, function(i) result[host.category(i)] = true end)
  return result
end

function inventory.latest(count, category)
  local rows, positions = {}, {}
  programs(count, function(i)
    if host.category(i) ~= category then return end
    local title = host.title(i)
    local position = positions[title]
    if not position then
      rows[#rows + 1] = i
      positions[title] = #rows
    elseif host.version(i) > host.version(rows[position]) then
      rows[position] = i
    end
  end)
  return rows
end

function inventory.copies(count, title)
  local matches = {}
  programs(count, function(i)
    if host.title(i) == title then matches[#matches + 1] = i end
  end)
  return matches
end

function inventory.installed(count, title, version)
  local copies = inventory.copies(count, title)
  for i = 1, #copies do
    if host.version(copies[i]) == version then return true end
  end
  return false
end

return inventory
