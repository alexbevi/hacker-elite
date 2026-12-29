-- SPDX-License-Identifier: GPL-3.0-or-later

local function register(pending_bank)
  if pending_bank then host.open_account() end
  host.set_rank()
  host.deliver()
  return nil
end

return {register = register}
