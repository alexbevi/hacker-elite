-- SPDX-License-Identifier: GPL-3.0-or-later

local function admit(warm_up, registered)
  return registered and not warm_up
end

return {admit = admit}
