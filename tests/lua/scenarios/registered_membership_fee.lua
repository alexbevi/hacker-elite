-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  assert(host.balance() == -500, "The selected rule did not collect both fees")
  assert(host.replay(true), "The registered fee changed the saved settlement, recipient order, or successor")
  assert(host.replay(false), "An unregistered fee published part of the tied settlement")
  return nil
end

return {run = run}
