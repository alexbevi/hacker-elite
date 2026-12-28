-- SPDX-License-Identifier: GPL-3.0-or-later

local function replace(_, pending)
  return pending ~= "close"
end

return {replace = replace}
