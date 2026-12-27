-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local function dispatch()
  host.deliver_gateway_exchange(host.exchange_definition())
  return nil
end

return { accepts = accepts, dispatch = dispatch }
