-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local catalog = "hacker-elite:gateway.exchange."

local function dispatch()
  host.deliver_gateway_exchange(host.exchange_definition(), catalog .. "sender",
    catalog .. "ready.subject", catalog .. "ready.body")
  return nil
end

return { accepts = accepts, dispatch = dispatch }
