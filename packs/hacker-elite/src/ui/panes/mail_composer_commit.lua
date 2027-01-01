-- SPDX-License-Identifier: GPL-3.0-or-later

local reserved = string.byte("`")

local function accept(_, text)
  for index = 1, #text do
    if text:byte(index) == reserved then return false end
  end
  return true
end

return { accept = accept }
