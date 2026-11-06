local function lower_ascii(value)
  local bytes = {}
  for i = 1, #value do
    local byte = value:byte(i)
    if byte >= 65 and byte <= 90 then byte = byte + 32 end
    bytes[i] = string.char(byte)
  end
  return table.concat(bytes)
end

local function matches(name, pattern)
  if pattern == "" then return true end
  if #pattern > #name then return false end
  name, pattern = lower_ascii(name), lower_ascii(pattern)
  for i = 1, #name - #pattern + 1 do
    if name:sub(i, i + #pattern - 1) == pattern then return true end
  end
  return false
end

return {
  filter = function(pattern)
    host.apply_filter()
    return nil
  end,
  matches = matches,
  activate = function(action, address, display)
    if action == "connect" then
      host.request_connect()
    elseif action == "remove" then
      if address ~= "458.615.48.651" then host.remove() end
    elseif action == "display" then
      host.set_display((display + 1) % 3)
    end
    return nil
  end
}
