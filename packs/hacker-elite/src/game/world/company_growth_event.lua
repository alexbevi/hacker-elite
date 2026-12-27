-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch(_, deadline)
  host.grow_companies()
  host.reschedule(host.company_growth_deadline(deadline))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
