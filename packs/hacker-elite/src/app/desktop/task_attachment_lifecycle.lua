-- SPDX-License-Identifier: GPL-3.0-or-later

local function admit(phase)
  return phase == "entry" or phase == "reveal" or phase == "service"
end

return {admit = admit}
