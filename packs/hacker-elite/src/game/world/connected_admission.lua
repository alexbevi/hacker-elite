-- SPDX-License-Identifier: GPL-3.0-or-later

local function admit(activity, monitor, mail_only)
  return activity or monitor or mail_only
end

local function admit_facts(activity, monitor, actor_world_available)
  if activity or monitor then return true end
  return actor_world_available and host.recipient_queue_nonempty()
end

return { admit = admit, admit_facts = admit_facts }
