-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  assert(host.rng_advanced(), "The selected stock rules did not publish RNG")
  assert(host.replay(true), "Registered growth changed company histories, RNG, or the saved successor")
  assert(host.replay(false), "Unregistered growth published part of the tied update")
  return nil
end

local function verify_indices()
  assert(not host.company_changed(1), "A company outside the requested indices changed")
  assert(host.company_changed(3) and host.company_changed(2), "The selected companies did not grow")
  assert(host.same_other_effects(), "Changing company selection changed the tied fee or queue")
  return nil
end

local function verify_active_month()
  assert(host.matches_month_offset(1), "Active quote selection changed prices, growth, RNG, or tied effects")
  return nil
end

return {run = run, verify_indices = verify_indices, verify_active_month = verify_active_month}
