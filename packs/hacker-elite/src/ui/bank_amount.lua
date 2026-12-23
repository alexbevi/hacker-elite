-- SPDX-License-Identifier: GPL-3.0-or-later
local function space(byte)
  return byte == 32 or (byte and byte >= 9 and byte <= 13)
end

local function digit(byte)
  return byte and byte >= 48 and byte <= 57
end

local function decimal(text, prefix)
  local i = 1
  local negative = false
  if prefix then
    while space(text:byte(i)) do i = i + 1 end
    local sign = text:sub(i, i)
    negative = sign == "-"
    if negative or sign == "+" then i = i + 1 end
  end
  local first = i
  local value = 0
  while digit(text:byte(i)) do
    value = value * 10 + text:byte(i) - 48
    if value > 2147483648 then return nil end
    i = i + 1
  end
  if i == first or (not prefix and i <= #text) then return nil end
  if negative then return -value end
  if value < 2147483648 then return value end
end

local function transfer(amount, destination, placeholder)
  local marker = placeholder:sub(1, 15)
  local value = amount:sub(1, 15)
  if destination:sub(1, 15) == marker or value == marker then return "placeholder", "" end
  local parsed = decimal(value, true)
  if not parsed then return "invalid", "" end
  return "submit", tostring(parsed)
end

local function loan(amount)
  local parsed = decimal(amount, false)
  if not parsed or parsed <= 0 then return "invalid", "" end
  return "submit", tostring(parsed)
end

return { transfer = transfer, loan = loan }
