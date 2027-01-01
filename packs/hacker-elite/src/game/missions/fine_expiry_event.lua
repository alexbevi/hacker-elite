-- SPDX-License-Identifier: GPL-3.0-or-later
local effects = (...).fine_expiry_effects

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  host.apply_fine_expiry("missions.fine-expiry-flow")
  host.reschedule(host.event_deadline(effects.expiry))
  return nil
end

return {accepts = accepts, dispatch = dispatch}
