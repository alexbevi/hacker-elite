-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).gateway_seizure_effects

local function run()
  effects.complete(host.prepare_gateway_seizure())
  return nil
end

local function warn()
  host.prepare_gateway_warning()
  effects.complete_warning()
  return nil
end

return {run = run, warn = warn}
