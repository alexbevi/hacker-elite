-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(restored, exchanged, recovered)
  if not restored then return "booted" end
  if exchanged then return "gateway-exchanged" end
  if recovered then return "gateway-recovered" end
  return "restored"
end

return {handle = handle}
