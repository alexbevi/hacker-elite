-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  for _, fixture in ipairs({"selected-scene-error", "selected-scene-foreign"}) do
    host.restore(fixture)
    assert(host.deadline(1, 2, false) > 0 and host.count() == 0)
    host.remember()
    assert(not host.dispatch() and host.unchanged() and host.storage_unchanged())
  end

  host.restore("selected-scene")
  local successor = host.date() + 45
  local retained = host.deadline(9, 1, true)
  assert(retained > 0 and host.dispatch())
  assert(host.count() == 1 and host.headline() == "Observatory opens")
  assert(host.deadline(1, 2, false) == 0 and host.deadline(2, 3, false) == successor)
  assert(host.deadline(9, 2, false) == 0 and host.deadline(9, 2, true) == successor)
  assert(host.deadline(9, 1, true) == retained and host.storage_unchanged())
  host.save()

  host.restore("selected-scene")
  assert(host.count() == 1 and host.headline() == "Observatory opens")
  assert(host.deadline(2, 3, false) == successor)
  host.at(successor)
  assert(host.dispatch() and host.count() == 1)
  host.at(successor + 1)
  assert(host.dispatch() and host.count() == 2 and host.headline() == "Observatory expands")
  assert(host.deadline(2, 3, false) == 0 and host.deadline(9, 2, true) == successor)
  return nil
end

return {run = run}
