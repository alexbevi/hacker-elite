-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("expire_and_reschedule", "hacker-elite:events.offer-expiry", "")
  return nil
end

local function expire_and_reschedule()
  local deadline, successor = 100, 604900
  host.expect_call("prepare_offer_expiry")
  host.expect_call("prune_offer_expiry_logs")
  host.expect_call("prune_offer_expiry_news")
  host.expect_call("remove_expired_offers")
  host.stub_index_integer("offer_expiry_deadline", deadline, successor)
  host.expect_integer("reschedule", successor)
  host.dispatch("", deadline, deadline + 2)
  assert(host.accepts(""))
  assert(not host.accepts("unexpected"))
  return nil
end

return { cases = cases, expire_and_reschedule = expire_and_reschedule }
