-- SPDX-License-Identifier: GPL-3.0-or-later

local function complete(outcome)
  if outcome == "escape" then
    host.apply_gateway_escape()
  elseif outcome == "disavow" then
    host.capture_gateway_disavowal("hacker-elite:seizure.disavowed.reason")
  else
    assert(outcome == "none")
    host.finish_gateway_seizure()
  end
end

local function complete_warning()
  host.apply_gateway_warning("world.gateway-warning-proximity")
end

return {complete = complete, complete_warning = complete_warning}
