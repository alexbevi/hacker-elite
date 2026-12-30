-- SPDX-License-Identifier: GPL-3.0-or-later

local expiry, followup = "missions.fine-expiry", "missions.fine-failure"

local function apply()
  for _ = 1, host.select_fine_expiry(expiry) do
    host.select_fine_followup(followup)
    host.remove_expired_fine()
  end
end

return {apply = apply, expiry = expiry}
