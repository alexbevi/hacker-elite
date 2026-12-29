-- SPDX-License-Identifier: GPL-3.0-or-later

local function deliver_mail()
  if not host.has_recipient_mail() then return nil end
  if not host.recipient_order_captured then
    host.deliver_recipient_mail()
  elseif host.recipient_order_captured() then
    host.deliver_remaining_recipient_mail()
  else
    host.deliver_fresh_recipient_mail()
  end
  return nil
end

local function sweep()
  host.computer_activity()
  deliver_mail()
  if host.dispatch_needs_candidate() or host.has_due_events() or host.has_recipient_mail() then
    host.dispatch_due_events()
  end
  return nil
end

return { before_player = deliver_mail, sweep = sweep }
