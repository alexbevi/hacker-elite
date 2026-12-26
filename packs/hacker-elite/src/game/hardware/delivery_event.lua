-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local function dispatch()
  host.apply()
  return nil
end

return { accepts = accepts, dispatch = dispatch }
