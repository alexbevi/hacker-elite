-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(due, retained_sequence)
  local month = 30 * 86400
  local function check_complete(tick)
    assert(host.loan(tick) == 3151 and host.notices(tick) == 2)
    assert(host.noticed_loan(tick, 0) == 3050 and host.noticed_loan(tick, 1) == 3151)
    assert(host.deadline(tick, 0) == due + month and host.deadline(tick, 1) == due + 1 + month)
  end

  local failure = host.replay("default")
  assert(failure == "", failure)
  check_complete(0)

  failure = host.replay("cutoff-partial")
  assert(failure == "", failure)
  assert(host.loan(0) == 3050 and host.notices(0) == 1 and host.noticed_loan(0, 0) == 3050)
  assert(host.deadline(0, 0) == due + 1 and host.sequence(0) == retained_sequence)
  assert(host.deadline(0, 1) == due + month)
  check_complete(1)

  failure = host.replay("cutoff-future")
  assert(failure == "Invalid world dispatch cutoff" and host.unchanged(), failure)
  failure = host.replay("cutoff-rejected")
  assert(failure == "World dispatch update evaluation failed" and host.unchanged(), failure)
  assert(host.save_unchanged(), "Dispatch replay changed its source checkpoint")
  return nil
end

return { run = run }
