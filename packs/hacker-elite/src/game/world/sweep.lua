-- SPDX-License-Identifier: GPL-3.0-or-later

local function admit(activity, mail, due_events, full_preparation)
  return activity or mail or due_events or full_preparation
end

local function admit_facts(activity, mail, due_events, snapshot_requested, candidate_present, schedule_available)
  return admit(activity, mail, due_events, snapshot_requested or candidate_present or not schedule_available)
end

local function recipient_work(state_available, queue_nonempty, rules_active)
  return not state_available or queue_nonempty or not rules_active
end

local function admit_tick(activity, due_events, snapshot_requested, candidate_present, schedule_available,
    recipient_state_available, recipient_queue_nonempty, recipient_rules_active)
  local mail = recipient_work(recipient_state_available, recipient_queue_nonempty, recipient_rules_active)
  return admit_facts(activity, mail, due_events, snapshot_requested, candidate_present, schedule_available)
end

local function has_recipient_work()
  if not host.recipient_state_available then return host.has_recipient_mail() end
  return recipient_work(host.recipient_state_available(), host.recipient_queue_nonempty(), host.recipient_rules_active())
end

local function deliver_mail()
  if not has_recipient_work() then return nil end
  if not host.recipient_order_captured then
    host.deliver_recipient_mail()
  elseif host.recipient_order_captured() then
    host.deliver_remaining_recipient_mail()
  else
    host.deliver_fresh_recipient_mail()
  end
  return nil
end

local function dispatch_needs_candidate()
  if not host.full_snapshot_requested then return host.dispatch_needs_candidate() end
  return host.full_snapshot_requested() or host.world_candidate_present() or not host.world_schedule_available()
end

local function sweep()
  host.computer_activity()
  deliver_mail()
  if dispatch_needs_candidate() or host.has_due_events() or has_recipient_work() then
    host.dispatch_due_events()
  end
  return nil
end

return {
  admit = admit,
  admit_facts = admit_facts,
  admit_tick = admit_tick,
  before_player = deliver_mail,
  sweep = sweep,
}
