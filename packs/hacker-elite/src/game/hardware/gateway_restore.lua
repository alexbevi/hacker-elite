-- SPDX-License-Identifier: GPL-3.0-or-later

local function restore(restored, ready_exchange, self_destructed)
  if not restored then return "keep" end
  if ready_exchange then return "exchange" end
  if self_destructed then return "recover" end
  return "keep"
end

return {restore = restore}
