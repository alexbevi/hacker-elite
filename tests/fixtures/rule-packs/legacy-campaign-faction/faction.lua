-- SPDX-License-Identifier: GPL-3.0-or-later

local function name(captured, value)
  if captured and value == 7 then return "archive" end
  return "unknown"
end

local function alignment(faction)
  assert(faction == "archive")
  return 7
end

return {name = name, alignment = alignment}
