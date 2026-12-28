-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch(_, deadline)
  host.prepare_security_reset()
  host.complete_security_reset()
  host.reschedule(host.security_reset_deadline(deadline))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
