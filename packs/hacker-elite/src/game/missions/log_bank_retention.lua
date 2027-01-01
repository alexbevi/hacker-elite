-- SPDX-License-Identifier: GPL-3.0-or-later
local function expire(cutoff)
  for index = 1, host.log_bank_count() do
    host.expire_log_bank(index, cutoff)
  end
  return nil
end

return {expire = expire}
