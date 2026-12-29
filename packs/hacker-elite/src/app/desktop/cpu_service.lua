-- SPDX-License-Identifier: GPL-3.0-or-later

local function order(request, attachment_pending)
  local steps = {}
  local reopening = request == "show"
  if request ~= "none" and not reopening then table.insert(steps, "request") end
  table.insert(steps, "sync")
  if attachment_pending then table.insert(steps, "attach") end
  if reopening then table.insert(steps, "request") end
  if attachment_pending or reopening then table.insert(steps, "sync-after-presentation") end
  return table.concat(steps, " ")
end

return {order = order}
