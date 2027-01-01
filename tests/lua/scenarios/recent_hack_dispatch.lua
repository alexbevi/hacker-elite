-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  assert(host.recent() == 0 and host.current_period() == 20 and host.previous_period() == 0,
    "The tied events did not both apply the selected counter rule")
  assert(host.matches_staged(), "The direct counter update diverged from staged dispatch")
  assert(host.queue_matches(), "The tied successors changed order, identity or cadence")
  assert(host.rng_unchanged(), "Dispatch advanced the RNG")
  assert(host.save_round_trip(), "The counter updates and successors changed after save and decode")
  assert(host.local_recent(false) == 19, "The bundled rule changed a non-computer host")
  assert(host.local_recent(true) == 17, "The replacement skipped its selected host")
  assert(host.matches_host_selection(), "Host selection changed other counters or successors")
  assert(host.legacy_computer_count() > 1 and host.legacy_recent(true) == host.legacy_computer_count() and
    host.legacy_recent(false) == 1, "The legacy rule did not visit computers in reversed pack order")
  assert(host.legacy_saved_effects(), "Legacy traversal changed saved successors or RNG")

  for _, provider in ipairs({
    "recent-hacks-selected-failure",
    "recent-hacks-host-duplicate",
    "recent-hacks-legacy-incomplete",
    "recent-hacks-compat-bad-cadence",
    "recent-hacks-compat-flow-incomplete",
    "recent-hacks-compat-flow-failed",
  }) do
    assert(host.reject_without_publication(provider), provider .. " published writes or a successor")
  end
  return nil
end

return {run = run}
