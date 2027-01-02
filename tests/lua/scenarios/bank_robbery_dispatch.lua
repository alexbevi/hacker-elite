-- SPDX-License-Identifier: GPL-3.0-or-later

local scenarios = {
  {name = "clear", uplink = 310},
  {name = "caught", fixture = "receipt", uplink = 310, obituary = 9},
  {name = "ending-failure", pack = "ending-failure", fixture = "receipt", reject = true},
  {name = "repeated", fixture = "repeated", uplink = 310, obituary = 11},
  {name = "later-unsupported", fixture = "later", reject = true},
  {name = "custom", pack = "custom", uplink = 167, neuromancer = -19},
  {name = "legacy-save-custom", pack = "custom", fixture = "legacy-save", uplink = 174, neuromancer = -22},
  {name = "selected", pack = "selected", uplink = 183, neuromancer = -14},
  {name = "no-ratings", pack = "no-ratings", uplink = 160},
  {name = "rating-retry", pack = "rating-retry", reject = true, instruction_limit = true,
    retry = {score = 310, rating = 11, notices = 1}},
  {name = "selected-caught", pack = "selected-caught", uplink = 160, obituary = 9},
  {name = "foreign-rule", pack = "foreign-rule", reject = true},
  {name = "wrong-rule", pack = "wrong-rule", reject = true},
  {name = "missing-rule", pack = "missing-rule", reject = true},
  {name = "unsupported", pack = "unsupported", reject = true},
  {name = "unsupported-ignored", pack = "unsupported-ignored", reject = true},
  {name = "failure", pack = "failure", fixture = "legacy-save", reject = true,
    retry = {score = 460, rating = 12, notices = 2}},
  {name = "skipped-event", pack = "skipped-event", reject = true},
  {name = "legacy-event", pack = "legacy-event", uplink = 310},
  {name = "renamed-event", pack = "legacy-event", fixture = "renamed-save", reject = true},
  {name = "legacy-resolve", pack = "legacy-resolve", uplink = 310},
  {name = "compat-apply", pack = "compat-apply", uplink = 183, neuromancer = -14},
  {name = "compat-resolve", pack = "compat-resolve", uplink = 183, neuromancer = -14},
  {name = "compat-mismatch", pack = "compat-mismatch", reject = true},
  {name = "compat-failure", pack = "compat-failure", fixture = "legacy-save", reject = true,
    retry = {score = 460, rating = 12, notices = 2}},
  {name = "changed-event", pack = "changed-event", reject = true},
  {name = "duplicate-event", pack = "duplicate-event", reject = true},
  {name = "mail-first", pack = "mail-first", fixture = "mail", uplink = 1050},
  {name = "reselected", pack = "reselected", uplink = 160, obituary = 9},
  {name = "selected-receipts", pack = "selected-receipts", uplink = 160, obituary = 9},
  {name = "foreign-receipts", pack = "foreign-receipts", reject = true},
  {name = "changed-receipts", pack = "changed-receipts", reject = true},
}

local function cases()
  for _, case in ipairs(scenarios) do
    host.case(case.name, case.pack or "", case.fixture or "")
  end
  return nil
end

local function unchanged()
  assert(host.world_unchanged(), "Dispatch changed the live world before publication")
  assert(host.disk_unchanged(), "Dispatch wrote a slot before publication")
end

local function retry(expected)
  host.reopen(true)
  assert(host.saved_queue_opened() and host.disk_unchanged())
  assert(host.prepare(), host.error())
  assert(host.due_prefix_only())
  assert(host.uplink_score() == expected.score and host.uplink_rating() == expected.rating)
  assert(host.commit(false), host.error())
  host.save()
  assert(host.published() and host.rating_notices() == expected.notices)
end

local function stale_commit(terminal)
  host.balance_delta(1)
  assert(not host.commit(terminal), "Stale candidate was published")
  host.balance_delta(-1)
  unchanged()
end

local function publish_terminal(case)
  assert(host.speed() == 0 and host.obituary_uplink() == case.obituary)
  if case.name == "caught" then
    assert(host.same_initial_obituary(), "Later clear event rewrote a frozen obituary")
  elseif case.name == "repeated" then
    assert(host.obituary_computer() == "Current customer bank", "Later capture retained the prior reason")
  end
  assert(not host.commit(false), "Nonterminal commit accepted a terminal candidate")
  stale_commit(true)
  host.block_slot(true)
  assert(not host.commit(true), "Terminal publication accepted a failed save")
  host.block_slot(false)
  unchanged()
  assert(host.commit(true), host.error())
  assert(host.frozen_reload(), "Terminal reload changed the captured report")
end

local function run(name)
  local case
  for _, candidate in ipairs(scenarios) do
    if candidate.name == name then case = candidate break end
  end
  assert(case and host.saved_queue_opened() and host.disk_unchanged())
  local prepared = host.prepare()
  unchanged()
  if case.reject then
    assert(not prepared, "Rejected event produced a candidate")
    if case.instruction_limit then assert(host.instruction_limit(), host.error()) end
    if case.retry then retry(case.retry) end
    return nil
  end

  assert(prepared, host.error())
  assert(host.due_prefix_only(), "Dispatch changed the pending order or sequence")
  assert(host.finance_unchanged(), "Dispatch changed balances, logs or RNG")
  assert(host.uplink_score() == case.uplink and host.neuromancer_score() == (case.neuromancer or -16))
  assert(host.terminal() == (case.obituary ~= nil))
  if case.obituary then
    publish_terminal(case)
  else
    assert(host.speed() == 1)
    stale_commit(false)
    assert(host.commit(false), host.error())
    host.save()
    host.reopen(false)
  end
  assert(host.published(), "Publication or save/reload changed the prepared result")
  return nil
end

return {cases = cases, run = run}
