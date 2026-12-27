-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch(_, deadline)
  host.expire_due_fines()
  host.reschedule(host.fine_expiry_deadline(deadline))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
