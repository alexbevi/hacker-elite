-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local function dispatch()
  assert(host.apply_robbery_outcome("bank.robbery-outcome"), "Bank robbery outcome is unavailable")
  return nil
end

return { accepts = accepts, dispatch = dispatch }
