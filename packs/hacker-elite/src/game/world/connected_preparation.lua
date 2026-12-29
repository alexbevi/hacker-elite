-- SPDX-License-Identifier: GPL-3.0-or-later

local function recipient_mail_ready()
  if not host.connected() then return false end
  if host.actor_world_available then
    return host.actor_world_available() and host.recipient_queue_nonempty()
  end
  return host.has_recipient_mail()
end

local function prepare(activity_due)
  if activity_due then host.computer_activity() end
  if recipient_mail_ready() then host.deliver_recipient_mail() end
  return nil
end

return { prepare = prepare }
