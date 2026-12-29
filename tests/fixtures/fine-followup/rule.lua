-- SPDX-License-Identifier: GPL-3.0-or-later

local function schedule(now, amount, player)
  assert(player)
  local request = host.seizure(now + 200001, amount, "org.example.fine-dispatch:fine.alternate.reason")
  host.warning(request, now + 200000)
  host.schedule(request)
  assert(amount ~= 999, "Fixture rejected after staging both requests")
  return nil
end

return { schedule = schedule }
