-- SPDX-License-Identifier: GPL-3.0-or-later

local policy = (...).desktop_input_order

local function order()
  return policy.order("fallback")
end

return {order = order}
