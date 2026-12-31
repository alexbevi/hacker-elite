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

return {complete = complete}
