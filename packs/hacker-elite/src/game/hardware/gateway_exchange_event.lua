-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local catalog = "hacker-elite:gateway.exchange."

local function dispatch()
  host.select_gateway_delivery("hacker-elite:gateway.exchange")
  host.send_gateway_ready_notice(catalog .. "sender", catalog .. "ready.subject", catalog .. "ready.body")
  return nil
end

return { accepts = accepts, dispatch = dispatch }
