-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == "v1"
end

local function dispatch()
  local subject, gateway = host.seizure_subject(), host.seizure_gateway_id()
  if host.seizure_warning() then
    host.warn_gateway_seizure(subject, gateway)
  else
    host.resolve_gateway_seizure(subject, gateway)
  end
  return nil
end

return { accepts = accepts, dispatch = dispatch }
