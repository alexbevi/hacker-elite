-- SPDX-License-Identifier: GPL-3.0-or-later

local function deliver_mail()
  if host.has_recipient_mail() then
    host.deliver_recipient_mail()
  end
  return nil
end

local function sweep()
  host.computer_activity()
  deliver_mail()
  host.dispatch_due_events()
  return nil
end

return { before_player = deliver_mail, sweep = sweep }
