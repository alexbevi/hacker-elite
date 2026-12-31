-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == "v1"
end

local effects = (...).gateway_seizure_effects

local function dispatch()
  local subject, gateway = host.seizure_subject(), host.seizure_gateway_id()
  if host.seizure_warning() then
    host.warn_gateway_seizure(subject, gateway)
    return nil
  end

  effects.complete(host.prepare_gateway_seizure(subject, gateway))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
