-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(due, sequence)
  local function check(provider, legacy, expected_balance, notice_only)
    local failure = host.replay(provider, legacy)
    assert(failure == "", failure)
    assert(host.npc_balance() == expected_balance and host.player_balance() == (notice_only and 1000 or 400), provider)
    assert(host.npc_receipts() == (notice_only and 0 or 2) and host.npc_notices() == 2, provider)
    local sender = notice_only and "Membership Office" or "Uplink Corporation"
    assert(host.notice_sender(0) == sender and host.notice_sender(1) == sender, provider)
    assert(host.notice_fee(0) == 300 and host.notice_fee(1) == 300, provider)
    assert(host.deadline(0) == due + 30 * 86400 and host.deadline(1) == due + 30 * 86400, provider)
    assert(host.sequence(0) == sequence and host.sequence(1) == sequence + 1, provider)
    assert(host.same_rng() and host.same_save(), provider)
  end

  for _, legacy in ipairs({false, true}) do
    check("default", legacy, -800)
    check("membership-debit-custom", legacy, -850)
    local failure = host.replay("membership-debit-rejected", legacy)
    assert(failure ~= "" and host.world_unchanged() and host.same_save(),
      "An invalid second debit published part of the tied settlement")
  end
  check("membership-legacy-charge", false, -800)
  check("membership-legacy-charge", true, -200, true)

  local failure = host.replay("membership-legacy-selected", true)
  assert(failure == "", failure)
  assert(host.npc_balance() == -450 and host.player_balance() == 750)
  assert(host.npc_receipts() == 2 and host.npc_notices() == 2)
  for i = 0, 1 do
    assert(host.notice_fee(i) == 125)
    assert(host.deadline(i) == due + 30 * 86400 + 19)
    assert(host.sequence(i) == sequence + i)
  end
  assert(host.same_rng() and host.same_save())

  failure = host.replay("membership-legacy-foreign", true)
  assert(failure ~= "" and host.world_unchanged() and host.same_save())
  return nil
end

return { run = run }
