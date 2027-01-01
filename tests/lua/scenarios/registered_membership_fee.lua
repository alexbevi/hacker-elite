-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  assert(host.balance() == -500, "The selected rule did not collect both fees")
  assert(host.replay(true), "The registered fee changed the saved settlement, recipient order, or successor")
  assert(host.replay(false), "An unregistered fee published part of the tied settlement")
  return nil
end

local function verify_indices()
  assert(host.balance() == 100, "A Player outside the requested indices was charged")
  assert(host.player_unchanged(), "The replacement published a Player receipt, notice, or fine")
  assert(host.same_recipient_inbox(), "The selected accountless recipient lost its notices")
  assert(host.same_queue(), "The new order changed the recurring queue")
  assert(host.same_rng(), "A notice-only settlement consumed RNG")
  assert(host.same_save(), "The replacement wrote the pending checkpoint")
  return nil
end

local function verify_legacy_traversal()
  for _, provider in ipairs({"membership-compat", "membership-name-order", "membership-traversal-storage"}) do
    assert(host.legacy_replay(provider), provider .. " changed the tied fees, RNG, or successor")
  end
  return nil
end

return {run = run, verify_indices = verify_indices, verify_legacy_traversal = verify_legacy_traversal}
