-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local function dispatch()
  host.select_robbery_outcome("bank.robbery-outcome")
  return nil
end

return { accepts = accepts, dispatch = dispatch }
