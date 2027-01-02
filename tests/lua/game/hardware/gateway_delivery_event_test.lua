-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:events.gateway-exchange"
local payload = '{"cpus":1,"definition":"Gateway","memory":8,"security":0,"value":1000}'

local function cases()
  host.test("order_payload", target, "")
  host.test("deliver_once", target, "")
  host.test("legacy_notices", "hacker-elite:gateway.exchange-legacy-notice", "")
  host.test("legacy_removal_admission", "hacker-elite:gateway.exchange-removal-admission", "")
  host.test("legacy_install_completion", "hacker-elite:gateway.install-legacy-effects", "")
  return nil
end

local function order_payload()
  assert(not host.accepts(""))
  assert(host.accepts(payload))
  return nil
end

local function deliver_once()
  host.expect_string("select_gateway_delivery", "hacker-elite:gateway.exchange")
  host.expect_string_text("select_gateway_ready_sender", "gateway.exchange-sender", "Uplink Corporation")
  host.expect_four_strings("send_gateway_ready_notice", "Uplink Corporation", "hacker-elite:gateway.exchange.sender",
    "hacker-elite:gateway.exchange.ready.subject", "hacker-elite:gateway.exchange.ready.body")
  host.dispatch(payload, 100, 101)
  return nil
end

local function legacy_notices()
  local catalog = "hacker-elite:gateway.exchange."
  for _, stage in ipairs({"ordered", "ready", "removed"}) do
    host.expect_three_strings("notice", catalog .. "sender", catalog .. stage .. ".subject",
      catalog .. stage .. ".body")
    host.describe(stage)
  end
  return nil
end

local function legacy_removal_admission()
  assert(not host.admits(""))
  assert(host.admits("CPU (20 GHz)"))
  return nil
end

local function legacy_install_completion()
  host.fresh_invocations()
  host.expect_call("prepare_gateway_removal_notice")
  host.expect_call("complete_gateway_install")
  host.expect_call("send_gateway_removal_notice")
  host.run(false)

  host.expect_call("send_gateway_removal_notice")
  host.run(true)
  return nil
end

return {
  cases = cases,
  legacy_install_completion = legacy_install_completion,
  order_payload = order_payload,
  deliver_once = deliver_once,
  legacy_notices = legacy_notices,
  legacy_removal_admission = legacy_removal_admission,
}
