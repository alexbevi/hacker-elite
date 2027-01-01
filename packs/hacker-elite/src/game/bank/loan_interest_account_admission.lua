-- SPDX-License-Identifier: GPL-3.0-or-later

local function admit(live, _, registered)
  if live then return registered end
  return host.opening_accounts()
end

return {admit = admit}
