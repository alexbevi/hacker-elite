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

local function first_copies(count)
  local copies = {}
  programs(count, function(i)
    local title, version = host.title(i), host.version(i)
    local versions = copies[title]
    if not versions then
      versions = {}
      copies[title] = versions
    end
    if not versions[version] then versions[version] = i end
  end)
  return copies
end

function inventory.launch_lookup(count)
  local copies
  return function(index, rounded)
    local version = rounded or host.rounded_version(index)
    if host.version(index) == version then return index end
    copies = copies or first_copies(count)
    return copies[host.title(index)][version] or 0
  end
end

function inventory.launch_candidates(count, rows)
  local candidates = {}
  local select = inventory.launch_lookup(count)
  for position, index in ipairs(rows) do
    candidates[position] = select(index)
  end
  return candidates
end

return inventory
