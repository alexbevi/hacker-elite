-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch(_, deadline)
  local count = host.prepare_company_growth()
  for _ = 1, count do
    host.apply_company_growth()
  end
  host.publish_company_growth_rng()
  host.reschedule(host.company_growth_deadline(deadline))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
