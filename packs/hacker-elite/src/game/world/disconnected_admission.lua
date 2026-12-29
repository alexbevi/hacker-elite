-- SPDX-License-Identifier: GPL-3.0-or-later

local function admit(activity, mail, due_events, full_preparation)
  return activity or mail or due_events or full_preparation
end

local function admit_facts(activity, mail, due_events, snapshot_requested, candidate_present, schedule_available)
  return activity or mail or due_events or snapshot_requested or candidate_present or not schedule_available
end

return { admit = admit, admit_facts = admit_facts }
