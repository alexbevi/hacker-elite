-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local notices = (...).gateway_exchange_notices
local sender = "Uplink Corporation"

local function dispatch()
  notices.ready(function()
    host.select_gateway_delivery("hacker-elite:gateway.exchange")
  end, function()
    host.send_gateway_ready_notice(sender, notices.recipe("ready"))
  end)
  return nil
end

return { accepts = accepts, dispatch = dispatch }
