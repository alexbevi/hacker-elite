-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:events.gateway-exchange"
local payload = '{"cpus":1,"definition":"Gateway","memory":8,"security":0,"value":1000}'

local function cases()
  host.test("order_payload", target, "")
  host.test("deliver_once", target, "")
  return nil
end

local function order_payload()
  assert(not host.accepts(""))
  assert(host.accepts(payload))
  return nil
end

local function deliver_once()
  host.stub_text("exchange_definition", "Gateway")
  host.expect_string("stage_gateway_exchange", "Gateway")
  host.expect_three_strings("send_gateway_ready_notice", "hacker-elite:gateway.exchange.sender",
    "hacker-elite:gateway.exchange.ready.subject", "hacker-elite:gateway.exchange.ready.body")
  host.dispatch(payload, 100, 101)
  return nil
end

return { cases = cases, order_payload = order_payload, deliver_once = deliver_once }
