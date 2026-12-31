-- SPDX-License-Identifier: GPL-3.0-or-later

local alignments = {arc = -1, arunmor = 1}
local names = {[alignments.arc] = "arc", [0] = "unaligned", [alignments.arunmor] = "arunmor"}

local function name(captured, alignment)
  if not captured then return "unknown" end
  return names[alignment] or "unknown"
end

local function alignment(faction)
  local value = alignments[faction]
  if value == nil then error("Invalid campaign faction selection") end
  return value
end

return {name = name, alignment = alignment}
