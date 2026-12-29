-- SPDX-License-Identifier: GPL-3.0-or-later

local function admit(activity, monitor, mail_only)
  return activity or monitor or mail_only
end

return { admit = admit }
