-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == "v1"
end

local function dispatch()
  local subject, gateway = host.seizure_subject(), host.seizure_gateway_id()
  if host.seizure_warning() then
    host.warn_gateway_seizure(subject, gateway)
    return nil
  end

  local outcome = host.prepare_gateway_seizure(subject, gateway)
  if outcome == "escape" then
    host.apply_gateway_escape()
  elseif outcome == "disavow" then
    host.capture_gateway_disavowal("hacker-elite:seizure.disavowed.reason")
  else
    host.finish_gateway_seizure()
  end
  return nil
end

return { accepts = accepts, dispatch = dispatch }
