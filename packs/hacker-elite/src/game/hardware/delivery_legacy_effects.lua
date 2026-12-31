-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).hardware_delivery_effects

local function run(authored_warning, authored_install)
  local describe = not authored_warning and not authored_install and host.default_hardware_notice
  local complete = authored_install and host.stage_hardware_installation or host.complete_hardware_delivery
  effects.deliver(host.prepare_hardware_delivery, describe, complete)
  return nil
end

return {run = run}
