-- SPDX-License-Identifier: GPL-3.0-or-later

local expected_failures = {
  ["opening-failed"] = "World sweep evaluation failed",
  ["opening-duplicate"] = "World sweep evaluation failed",
  ["opening-omitted"] = "World sweep omitted a required operation",
  ["opening-selected-failure"] = "World sweep evaluation failed",
  ["opening-selected-foreign"] = "Pack policy must belong to the owner or selected provider",
  ["opening-selected-invalid"] = "Invalid opening world sweep contract",
  ["opening-update-initializer"] = "World dispatch update evaluation failed",
  ["opening-update-failure"] = "World dispatch update evaluation failed",
  ["opening-interest-failure"] = "Scheduled world event evaluation failed",
}

local function run(mode)
  local failure = host.advance()
  local expected = expected_failures[mode]
  if expected then
    assert(host.contains(failure, expected), failure)
    assert(host.unchanged(), "Rejected opening sweep published its cursor or effects")
    return nil
  end

  assert(failure == "", failure)
  assert(host.cursor() == host.date() + 2)
  assert(host.next_interest() == 30 * 86400, "Opening changed the interest successor phase")
  if mode == "opening-interest-deferred" then
    assert(host.loan() == 3000 and host.interest_notices() == 0)
    assert(host.pending_mail() == 0, "Deferring interest also deferred recipient mail")
    return nil
  end
  assert(host.loan() == 3050)
  if mode == "worker-selected-sweep" then
    assert(host.speed() == 2, "Opening dispatch did not use the selected update flow")
  end
  assert(host.pending_mail() == 0 and host.new_messages() > 1)
  local expected_interest_first = mode == "opening-events-first" or mode == "opening-selected"
  local interest_first = host.first_new_subject() == "hacker-elite:loan-interest.subject"
  assert(interest_first == expected_interest_first, "Opening sweep did not use the selected order")
  return nil
end

return {run = run}
