-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:world.membership-fee"
local receipt = "hacker-elite:membership-fee.receipt"
local identity = "Uplink Corporation"
local sender = "hacker-elite:membership-fee.sender"
local subject = "hacker-elite:membership-fee.subject"
local body = "hacker-elite:membership-fee.body"

local function cases()
  for _, name in ipairs({"positive_ranks", "empty_cohort", "cadence"}) do
    host.test(name, target, "")
  end
  host.test("opening_eligibility", "hacker-elite:world.membership-fee-opening", "")
  host.test("npc_debit", "hacker-elite:world.actor-account-debit", "")
  host.test("legacy_charge", "hacker-elite:world.actor-account-legacy-charge", "")
  return nil
end

local function opening_eligibility()
  assert(host.seed_allowed(true, true, true))
  assert(not host.seed_allowed(false, true, true))
  assert(not host.seed_allowed(true, false, true))
  assert(not host.seed_allowed(true, true, false))
  return nil
end

local function positive_ranks()
  local names = {"Middle", "Zulu", "Gamma", "Alpha", "Yankee"}
  for a, left in ipairs(names) do
    for b, right in ipairs(names) do
      local comparison = left == right and 0 or (left < right and -1 or 1)
      host.stub_binary_integer("actor_compare", a, b, comparison)
    end
  end
  for index, rank in ipairs({0, 1, -1, 16, 2}) do
    host.stub_index_integer("rank", index, rank)
  end
  host.stub_index_flag("has_account", 2, true)
  host.stub_index_flag("has_account", 4, false)
  host.stub_index_flag("has_account", 5, true)
  host.stub_index_flag("is_player", 2, false)
  host.stub_index_flag("is_player", 5, true)
  host.expect_notice_recipe("send_notice", 4, identity, sender, subject, body, "fee", 300)
  host.expect_person_debit("debit_person", "world.actor-account-debit", 2, 300, receipt)
  host.expect_notice_recipe("send_notice", 2, identity, sender, subject, body, "fee", 300)
  host.expect_two_integers_string("debit_player", 5, 300, receipt)
  host.expect_notice_recipe("send_notice", 5, identity, sender, subject, body, "fee", 300)
  host.collect(5)
  return nil
end

local function empty_cohort()
  host.collect(0)
  return nil
end

local function cadence()
  local day = 86400
  local month = 30 * day
  local december = 11 * month + 17 * day + 18
  local due = 12 * month + 3661
  assert(host.next_deadline(december, true) == due)
  assert(host.next_deadline(due + 7, false) == due + month + 7)
  return nil
end

local function npc_debit()
  assert(host.subtract(-200, 300) == -500)
  assert(host.subtract(-2147483648, 300) == 2147483348)
  return nil
end

local function legacy_charge()
  host.expect_call("debit")
  host.expect_strings("notice", identity, "fee")
  host.run(true, true)
  host.expect_strings("notice", identity, "fee")
  host.run(true, false)
  host.expect_strings("notice", identity, "fee")
  host.run(false, false)
  return nil
end

return {
  cases = cases,
  positive_ranks = positive_ranks,
  empty_cohort = empty_cohort,
  cadence = cadence,
  opening_eligibility = opening_eligibility,
  npc_debit = npc_debit,
  legacy_charge = legacy_charge,
}
