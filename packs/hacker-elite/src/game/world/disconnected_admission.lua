-- SPDX-License-Identifier: GPL-3.0-or-later

local function admit(activity, mail, due_events, full_preparation)
  return activity or mail or due_events or full_preparation
end

return { admit = admit }
