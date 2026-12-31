-- SPDX-License-Identifier: GPL-3.0-or-later

local expiry, followup = "missions.fine-expiry", "missions.fine-failure"

local function apply(prepare, schedule_followup)
  for _ = 1, prepare() do
    schedule_followup()
    host.remove_expired_fine()
  end
end

local function apply_selected()
  apply(function() return host.select_fine_expiry(expiry) end,
        function() host.select_fine_followup(followup) end)
end

return {apply = apply, apply_selected = apply_selected, expiry = expiry}
