-- SPDX-License-Identifier: GPL-3.0-or-later

local function selected_sweep(mode)
  assert(host.prepare(false) == "" and host.unchanged() and not host.has_world(),
    "An idle tick ran the sweep selector")
  host.publish()
  host.queue_mail()
  host.make_due()

  local expected = ({
    ["selected-sweep-failure"] = "World sweep evaluation failed",
    ["selected-sweep-foreign"] = "Pack policy must belong to the owner or selected provider",
    ["selected-sweep-invalid"] = "Invalid disconnected world sweep contract",
  })[mode]
  local failure = host.prepare(false)
  if expected then
    assert(host.contains(failure, expected) and host.unchanged(), failure)
    assert(host.pending_mail() > 0 and host.loan() == 3000, "Rejected selection published mail or interest")
    return nil
  end

  assert(failure == "" and host.has_world() and host.unchanged(), failure)
  assert(host.first_new_subject() == "hacker-elite:loan-interest.subject",
    "The selected sweep did not dispatch interest before delivering the pending mail")
  if mode == "worker-selected-sweep" then
    assert(host.detached_matches() and host.unchanged(), "Worker selection diverged from the inline sweep")
  end
  host.publish()
  if mode == "worker-selected-sweep" then
    assert(host.speed() == 2, "Worker dispatch did not use the selected update flow")
  end
  assert(host.loan() == 3050 and host.pending_mail() == 0, "The selected sweep lost required work")
  return nil
end

local function run(mode)
  if mode:sub(1, #"selected-sweep") == "selected-sweep" or mode == "worker-selected-sweep" then
    return selected_sweep(mode)
  end

  if mode == "decline-snapshot" or mode == "decline-unknown-schedule" then
    if mode == "decline-unknown-schedule" then host.forget_schedule() end
    local failure = host.prepare(mode == "decline-snapshot")
    assert(failure == "Disconnected tick admission declined required world work", failure)
    assert(host.unchanged(), "Declining required preparation published the tick")
    return nil
  end

  if mode == "decline-recipient-mail" then
    host.queue_mail()
    local failure = host.prepare(false)
    assert(failure == "Disconnected tick admission declined required world work", failure)
    assert(host.unchanged() and host.pending_mail() > 0, "Declining required delivery published the tick")
    return nil
  end

  if mode == "missing-recipient-state" then
    host.forget_recipient_state()
    local failure = host.prepare(false)
    assert(failure == "Mail dispatch requires initialized active rules", failure)
    assert(host.unchanged(), "A failed recipient sweep published the tick")
    return nil
  end

  local cursor = host.cursor()
  local failure = host.prepare(false)
  if mode == "admit-idle-sweep" then
    assert(failure ~= "" and host.unchanged(), "A failed idle sweep published the tick")
    return nil
  end

  assert(failure == "", failure)
  assert(not host.has_world() and host.unchanged(), "An idle sweep prepared or published world effects")
  host.publish()
  assert(host.cursor() > cursor, "The idle sweep lost clock progress")

  if mode == "admit-idle-default" then
    local loan = host.loan()
    host.queue_mail()
    assert(host.prepare(false) == "" and host.has_world() and host.unchanged())
    host.publish()
    assert(host.pending_mail() == 0 and host.loan() == loan, "Mail-only sweep lost delivery or ran interest early")
    return nil
  end

  host.make_due()
  local expected = mode == "omit-idle-dispatch" and "World sweep omitted a required operation"
    or "Disconnected tick admission declined required world work"
  assert(host.prepare(false) == expected and host.unchanged(), "Required queue work was dropped")
  return nil
end

return {run = run}
