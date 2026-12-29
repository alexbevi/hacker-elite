-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("attempt_and_reschedule", "hacker-elite:events.mission-generation", "")
  return nil
end

local function attempt_and_reschedule()
  local deadline, successor = 100, 43300
  host.expect_string("prepare_mission_offers", "missions.generate")
  host.expect_string("capture_offer_contacts", "missions.contact-facts")
  host.stub_integer("event_deadline", "missions.generate", successor)
  host.expect_integer("reschedule", successor)
  host.dispatch("", deadline, deadline + 2)
  assert(host.accepts(""))
  assert(not host.accepts("unexpected"))
  return nil
end

return { cases = cases, attempt_and_reschedule = attempt_and_reschedule }
