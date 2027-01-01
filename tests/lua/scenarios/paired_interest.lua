-- SPDX-License-Identifier: GPL-3.0-or-later
local month = 30 * 86400

local function event(slot, deadline, sequence)
  assert(host.named_interest(slot))
  assert(host.deadline(slot) == deadline and host.sequence(slot) == sequence)
end

local function notice(index, date, amount, loan)
  assert(host.notice(index, "date") == date)
  assert(host.notice(index, "interest") == amount and host.notice(index, "loan") == loan)
end

local function queue(deadline, sequence)
  assert(host.first_deadline() == deadline and host.next_sequence() == sequence)
  assert(host.same_tail(), "Interest changed unrelated queued events")
  assert(host.balance() == 3000 and host.same_rng(), "Interest changed cash or RNG")
end

local function restore(provider)
  host.restore(provider)
  assert(host.save_unchanged(), "Opening rewrote the source checkpoint")
end

local function replay_tied(due, sequence)
  host.remember()
  for _, provider in ipairs({
    "interest-handler-legacy", "interest-handler-staged",
    "interest-handler-staged-original", "interest-handler-defer",
    "interest-handler-drop", "interest-compat-original",
    "interest-compat-immediate", "interest-compat-staged",
    "interest-compat-second-error",
  }) do
    restore(provider)
    local ok = host.advance(due + 1)
    if provider == "interest-handler-drop" or provider == "interest-handler-staged-original" or
       provider == "interest-compat-second-error" then
      assert(not ok and host.unchanged(), provider .. " published a rejected charge")
    elseif provider == "interest-handler-defer" then
      assert(ok and host.loan() == 3000 and host.notices() == 0)
      local next_due = due + month + 45
      event(1, next_due, sequence)
      event(2, next_due, sequence + 1)
      queue(next_due, sequence + 2)
    elseif provider:sub(1, #"interest-compat-") == "interest-compat-" then
      assert(ok and host.loan() == 3010 and host.notices() == 2)
      event(1, due + 60, sequence)
      event(2, due + 60, sequence + 1)
      queue(due + 60, sequence + 2)
      notice(1, due + 1, 5, 3005)
      notice(2, due + 1, 5, 3010)
    else
      assert(ok and host.same_reference(), provider .. " diverged from the default tied replay")
    end
    assert(host.save_unchanged(), provider .. " rewrote the checkpoint")
  end
  restore("")
  assert(host.advance(due + 1) and host.same_reference())
end

local function run(due, gap, first_sequence, sequence)
  restore("")
  assert(host.same_saved())
  assert(host.advance(due) and host.loan() == 3000 and host.notices() == 0,
         "Interest ran at equality")
  event(1, due, first_sequence)
  event(2, due + gap, sequence - 1)
  queue(due, sequence)

  if gap > 0 then
    assert(host.advance(due + 1) and host.loan() == 3050 and host.notices() == 1)
    event(1, due + gap, sequence - 1)
    event(2, due + month, sequence)
    queue(due + gap, sequence + 1)
    host.save()
    restore("")
    assert(host.same_saved(), "Restoring the staggered checkpoint changed the pending charge")
  end

  assert(host.advance(due + gap + 1) and host.loan() == 3151 and host.notices() == 2)
  event(1, due + month, sequence)
  event(2, due + gap + month, sequence + 1)
  queue(due + month, sequence + 2)
  notice(1, due + 1, 50, 3050)
  notice(2, due + gap + 1, 101, 3151)

  if gap == 0 then replay_tied(due, sequence) end
  host.save()
  restore("")
  assert(host.same_saved(), "Reopening after settlement changed the world")
  return nil
end

return { run = run }
