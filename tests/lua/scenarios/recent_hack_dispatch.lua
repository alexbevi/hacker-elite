-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  assert(host.recent() == 0 and host.current_period() == 20 and host.previous_period() == 0,
    "The tied events did not both apply the selected counter rule")
  assert(host.queue_matches(), "The tied successors changed order, identity or cadence")
  assert(host.rng_unchanged(), "Dispatch advanced the RNG")
  assert(host.save_round_trip(), "The counter updates and successors changed after save and decode")

  for _, provider in ipairs({
    "recent-hacks-selected-failure",
    "recent-hacks-compat-bad-cadence",
    "recent-hacks-compat-flow-incomplete",
    "recent-hacks-compat-flow-failed",
  }) do
    assert(host.reject_without_publication(provider), provider .. " published writes or a successor")
  end
  return nil
end

return {run = run}
