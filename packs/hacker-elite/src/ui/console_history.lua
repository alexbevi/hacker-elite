-- SPDX-License-Identifier: GPL-3.0-or-later

local lines

local function open(count)
  lines = {}
  for row = 1, count do
    lines[row] = ""
  end
  return nil
end

local function compose(row)
  return lines[row]
end

local function handle(action, row, caption)
  if action == "roll" then
    for index = 1, #lines - 1 do
      lines[index] = lines[index + 1]
    end
  else
    assert(action == "set", "Unknown Console history operation")
  end
  lines[row] = caption
  return nil
end

return { open = open, compose = compose, handle = handle }
