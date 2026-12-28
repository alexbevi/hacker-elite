-- SPDX-License-Identifier: GPL-3.0-or-later

local function prefer_inbox(_, predecessor_pending)
  return predecessor_pending
end

return { prefer_inbox = prefer_inbox }
