-- SPDX-License-Identifier: GPL-3.0-or-later

local function choose(version, phase, loadable, storable)
  if version >= 2 then
    if phase == "awaiting" and loadable then return "load" end
    if phase == "ready" and storable then return "store" end
  end
  return "ignore"
end

return { choose = choose }
