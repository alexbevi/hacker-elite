-- SPDX-License-Identifier: GPL-3.0-or-later

local notices = (...).gateway_exchange_notices

local function run(authored)
  local send = authored and host.send_gateway_ready_notice or host.send_legacy_gateway_ready_notice
  notices.ready(host.stage_gateway_exchange, send)
  return nil
end

return {run = run}
