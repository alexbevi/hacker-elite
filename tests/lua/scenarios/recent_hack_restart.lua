-- SPDX-License-Identifier: GPL-3.0-or-later

local function open(provider, deadline)
  assert(host.open(provider), "Opening ran the saved recent-hack event")
  assert(host.deadline() == deadline, "Saved recent-hack deadline changed")
  host.advance(deadline + 1)
  assert(host.rng_unchanged(), "Recent-hack dispatch advanced the RNG")
end

local function check_state(deadline, recent)
  assert(host.deadline() == deadline, "Recent-hack successor changed")
  assert(host.counters_match(recent, 0, 0), "Recent-hack counters changed")
end

local function run()
  local april_first = host.date(4, 1)
  local april_eighth = host.date(4, 8)
  open("", april_first)
  if host.source_edit() then
    check_state(april_eighth + 90, 41)
    host.advance(april_eighth + 91)
    check_state(host.date(4, 15) + 180, 41)
    return nil
  end

  check_state(april_eighth, 41)
  assert(host.deletion_occurrence() == "again", "Deletion news ignored the default count")
  host.advance(april_eighth + 1)
  assert(host.matches_continuation(), "Fresh-process continuation changed the world, RNG or queue")

  for _, provider in ipairs({
    "recent-hacks-custom", "recent-hacks-legacy", "recent-hacks-selected",
    "recent-hacks-compat-immediate", "recent-hacks-compat-staged", "recent-hacks-compat-indexed",
  }) do
    open(provider, april_first)
    check_state(april_first + 17, 2)
    assert(host.deletion_occurrence() == "second", "Deletion news ignored the replacement count")
    host.advance(april_first + 18)
    check_state(april_first + 34, 0)
  end
  return nil
end

return {run = run}
