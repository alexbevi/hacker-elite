-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(_, blocked, close, work)
  if not blocked then
    if close then host.enqueue("close") end
    if work ~= "" then host.enqueue(work) end
  end
  return "dispatch"
end

return {handle = handle}
