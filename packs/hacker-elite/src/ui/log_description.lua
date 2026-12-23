-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:remote.logs.action."

local function transfer(index, kind, fields)
  local direction = kind == 6 and "transfer-to" or "transfer-from"
  local address = host.value(index, "data1", 1)
  local account = host.value(index, "data1", 2)
  if fields ~= 3 or #address == 0 or #address > 23 or #account == 0 or #account > 15 then
    return host.format(key .. "invalid-" .. direction)
  end

  host.string_arg("amount", host.value(index, "data2", 0))
  host.string_arg("address", address)
  host.string_arg("account", account)
  return host.format(key .. direction)
end

local function describe(index)
  local kind = host.number(index, "type")
  if kind == -1 then return host.format(key .. "deleted") end
  if kind == 2 or kind == 3 then
    host.string_arg("source", host.value(index, "source", 0))
    return host.format(key .. (kind == 2 and "established" or "closed"))
  end

  local fields = host.number(index, "fields")
  if kind == 6 or kind == 7 then return transfer(index, kind, fields) end
  if fields & 1 == 0 then return host.format(key .. "invalid") end

  if kind ~= 4 then host.string_arg("source", host.value(index, "source", 0)) end
  local data = host.value(index, "data1", 0)
  if kind == 4 or kind == 5 then
    host.string_arg("destination", data)
    return host.format(key .. (kind == 4 and "opened" or "routed"))
  end

  host.string_arg("description", data)
  return host.format(key .. "from")
end

return { describe = describe }
