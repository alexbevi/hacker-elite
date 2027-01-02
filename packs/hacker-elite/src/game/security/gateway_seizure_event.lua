-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == "v1"
end

local effects = (...).gateway_seizure_effects
local selector = "world.gateway-seizure-selector"

local function dispatch()
  host.select_gateway_seizure_subject("world.gateway-seizure-subject")
  if host.seizure_warning() then
    host.prepare_gateway_warning(selector)
    effects.complete_warning()
    return nil
  end

  effects.complete(host.select_gateway_seizure(selector))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
