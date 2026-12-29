-- SPDX-License-Identifier: GPL-3.0-or-later
local function eligible(speed, due_event, recipient_mail, computer_activity)
  return speed == 3 and (due_event or recipient_mail)
end

return { eligible = eligible }
