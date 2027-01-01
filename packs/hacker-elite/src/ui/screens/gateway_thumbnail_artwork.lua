-- SPDX-License-Identifier: GPL-3.0-or-later

local artwork = (...).gateway_artwork

local function picture_row(key)
  local list = key:sub(1, 6) == "offer:" and "offer" or "source"
  local prefix = list .. ":"
  assert(key:sub(1, #prefix) == prefix, "Unknown gateway image")
  for i = #prefix + 1, #key do
    local byte = key:byte(i)
    assert(byte >= 48 and byte <= 57, "Invalid gateway image index")
  end
  return list, math.tointeger(key:sub(#prefix + 1))
end

local function select(key, selected)
  local list, index
  if key == "first" then
    list, index = "source", 1
  elseif key == "thumbnail" then
    list, index = "offer", selected
  else
    list, index = picture_row(key)
  end
  assert(index and index > 0, "Invalid gateway image index")
  return artwork.stem(host.image_index(list, index), host.artwork_stem(list, index), true)
end

return {select = select}
