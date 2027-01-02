-- SPDX-License-Identifier: GPL-3.0-or-later

local function execution()
  for _, fixture in ipairs({"selected-scene-error", "selected-scene-foreign"}) do
    host.restore(fixture, "")
    assert(host.deadline(1, 2, false) > 0 and host.count() == 0)
    host.remember()
    assert(not host.dispatch() and host.unchanged() and host.storage_unchanged())
  end

  host.restore("selected-scene", "")
  host.rename_opening_scene()
  host.remember()
  assert(not host.dispatch() and host.unchanged() and host.storage_unchanged(),
         "An event alias published the saved scene")

  host.restore("selected-scene", "")
  local successor = host.date() + 45
  local retained = host.deadline(9, 1, true)
  assert(retained > 0 and host.dispatch())
  assert(host.count() == 1 and host.headline() == "Observatory opens")
  assert(host.deadline(1, 2, false) == 0 and host.deadline(2, 3, false) == successor)
  assert(host.deadline(9, 2, false) == 0 and host.deadline(9, 2, true) == successor)
  assert(host.deadline(9, 1, true) == retained and host.storage_unchanged())
  host.save()

  host.restore("selected-scene", "")
  assert(host.count() == 1 and host.headline() == "Observatory opens")
  assert(host.deadline(2, 3, false) == successor)
  host.at(successor)
  assert(host.dispatch() and host.count() == 1)
  host.at(successor + 1)
  assert(host.dispatch() and host.count() == 2 and host.headline() == "Observatory expands")
  assert(host.deadline(2, 3, false) == 0 and host.deadline(9, 2, true) == successor)
  return nil
end

local function admission()
  host.restore("selected-scene", "")
  local retained_date = host.deadline(9, 1, true)
  local retained_sequence = host.sequence(9, 1, true)
  assert(retained_date > 0 and retained_sequence > 0 and host.deadline(9, 1, false) == 0)
  local opening_date = host.deadline(1, 2, false)
  local opening_sequence = host.sequence(1, 2, false)
  assert(opening_date > 0 and opening_sequence > 0)
  host.save()

  host.restore("selected-scene", "defer-all")
  assert(host.deadline(1, 2, false) == 0 and host.deadline(1, 2, true) == opening_date)
  assert(host.sequence(1, 2, true) == opening_sequence)
  assert(host.storage_unchanged())
  host.save()

  host.restore("selected-scene", "replaced-admit-all")
  assert(host.deadline(1, 2, false) == 0 and host.deadline(1, 2, true) == opening_date)
  assert(host.deadline(9, 1, false) == retained_date and host.sequence(9, 1, false) == retained_sequence)
  assert(host.storage_unchanged())

  host.restore("selected-scene", "admit-all")
  assert(host.deadline(1, 2, true) == 0 and host.deadline(1, 2, false) == opening_date)
  assert(host.sequence(1, 2, false) == opening_sequence)
  assert(host.deadline(9, 1, false) == retained_date and host.sequence(9, 1, false) == retained_sequence)
  assert(host.storage_unchanged())

  host.restore("selected-scene", "selected-admission-error")
  assert(host.deadline(9, 1, false) == retained_date)
  host.remember()
  assert(not host.dispatch() and host.unchanged() and host.storage_unchanged())

  host.restore("selected-scene", "selected-admission")
  assert(host.deadline(9, 1, false) == retained_date and host.sequence(9, 1, false) == retained_sequence)
  assert(host.deadline(9, 1, true) == 0 and host.storage_unchanged())
  local successor = host.date() + 45
  assert(host.dispatch())
  assert(host.count() == 1 and host.headline() == "Observatory opens")
  assert(host.deadline(9, 2, false) == successor and host.deadline(2, 3, true) == successor)
  local ready_sequence = host.sequence(9, 2, false)
  local deferred_sequence = host.sequence(2, 3, true)
  assert(ready_sequence > deferred_sequence and deferred_sequence > 0)
  host.save()

  host.restore("selected-scene", "selected-admission")
  assert(host.deadline(9, 2, false) == successor and host.sequence(9, 2, false) == ready_sequence)
  assert(host.deadline(2, 3, true) == successor and host.sequence(2, 3, true) == deferred_sequence)
  host.at(successor + 1)
  assert(host.dispatch() and host.count() == 2 and host.headline() == "Observatory expands")
  assert(host.deadline(9, 2, false) == 0 and host.deadline(2, 3, true) == successor)
  assert(host.deadline(9, 1, false) == retained_date and host.sequence(9, 1, false) == retained_sequence)
  return nil
end

local function handler_admission()
  local function dispatch(fixture)
    host.restore(fixture, "")
    local successor = host.date() + 45
    assert(host.deadline(1, 2, false) > 0 and host.count() == 0)
    assert(host.dispatch() and host.count() == 1 and host.headline() == "Observatory opens")
    assert(host.deadline(1, 2, false) == 0 and host.storage_unchanged())
    return successor
  end

  local successor = dispatch("scene-admission-selected")
  local first = host.sequence(2, 3, false)
  local second = host.sequence(9, 2, true)
  assert(first > 0 and second > first)
  assert(host.deadline(2, 3, false) == successor and host.deadline(9, 2, true) == successor)

  assert(dispatch("scene-admission-authored") == successor)
  assert(host.deadline(2, 3, false) == 0 and host.deadline(9, 2, true) == 0)
  assert(host.deadline(2, 3, true) == successor and host.sequence(2, 3, true) == first)
  assert(host.deadline(9, 2, false) == successor and host.sequence(9, 2, false) == second)
  host.at(successor)
  assert(host.dispatch() and host.count() == 1)
  host.at(successor + 1)
  assert(host.dispatch() and host.count() == 2 and host.headline() == "Observatory expands")
  assert(host.deadline(2, 3, true) == successor)

  for _, fixture in ipairs({"scene-admission-foreign", "scene-admission-missing"}) do
    host.restore(fixture, "")
    host.remember()
    assert(not host.dispatch() and host.unchanged() and host.storage_unchanged())
  end
  return nil
end

local function handler_completion()
  host.restore("scene-admission-authored", "")
  assert(host.dispatch())
  local deadline = host.deadline(9, 2, false)
  local admitted = host.sequence(9, 2, false)
  local deferred = host.sequence(2, 3, true)
  assert(deadline > 0 and admitted > deferred and deferred > 0)
  host.remember()

  host.restore("scene-completion-authored", "")
  assert(host.dispatch() and host.count() == 1 and host.headline() == "Observatory opens")
  assert(host.deadline(9, 2, false) == deadline and host.deadline(2, 3, true) == deadline)
  assert(host.sequence(9, 2, false) == admitted and host.sequence(2, 3, true) == deferred)
  assert(host.same_rng() and host.storage_unchanged())

  host.restore("scene-completion-foreign", "")
  host.remember()
  assert(not host.dispatch() and host.unchanged() and host.same_rng() and host.storage_unchanged())
  return nil
end

local function compatibility()
  for _, fixture in ipairs({"compat-scene-apply", "compat-scene-immediate", "compat-scene-staged"}) do
    host.restore(fixture, "")
    local successor = host.date() + 45
    local retained = host.deadline(9, 1, true)
    local retained_sequence = host.sequence(9, 1, true)
    host.remember()
    assert(retained > 0 and host.dispatch() and not host.same_rng())
    assert(host.count() == 1 and host.headline() == "Observatory opens")
    assert(host.deadline(1, 2, false) == 0 and host.deadline(2, 3, false) == successor)
    assert(host.deadline(9, 2, true) == successor and host.deadline(9, 1, true) == retained)
    assert(host.sequence(9, 1, true) == retained_sequence)
    host.at(successor + 1)
    assert(host.dispatch() and host.count() == 2 and host.headline() == "Observatory expands")
    assert(host.deadline(2, 3, false) == 0 and host.storage_unchanged())
  end

  for _, fixture in ipairs({"compat-scene-error", "compat-scene-flow-error"}) do
    host.restore(fixture, "")
    host.remember()
    assert(not host.dispatch() and host.unchanged() and host.same_rng() and host.storage_unchanged(), fixture)
  end
  return nil
end

local function completion(fixture)
  host.restore(fixture, "completion-invalid")
  host.remember()
  assert(not host.dispatch() and host.unchanged() and host.storage_unchanged(),
         "An omitted admission published newly queued scenes")

  host.restore(fixture, "completion-selected")
  local deadline = host.date() + 45
  assert(host.dispatch() and host.count() == 1 and host.headline() == "Observatory opens")
  assert(host.deadline(9, 2, false) == deadline and host.deadline(2, 3, true) == deadline)
  local admitted = host.sequence(9, 2, false)
  local deferred = host.sequence(2, 3, true)
  assert(admitted > deferred and deferred > 0 and host.storage_unchanged())
  host.save()

  host.restore(fixture, "completion-selected")
  assert(host.count() == 1 and host.headline() == "Observatory opens")
  assert(host.deadline(9, 2, true) == deadline and host.sequence(9, 2, true) == admitted)
  assert(host.deadline(2, 3, false) == deadline and host.sequence(2, 3, false) == deferred)
  host.at(deadline + 1)
  assert(host.dispatch() and host.count() == 2 and host.headline() == "Observatory expands")
  assert(host.deadline(9, 2, true) == deadline and host.storage_unchanged())
  return nil
end

local function defaults()
  local runnable = {"hacker-elite:offer-expiry 0 0 100 1\n"}
  local deferred = {}
  local sequence = 2
  for act = 1, 14 do
    for scene = 1, 16 do
      local pair = act .. " " .. scene
      local row = pair .. " 100 " .. sequence .. "\n"
      if host.native_admits(act, scene) then
        runnable[#runnable + 1] = "hacker-elite:plot-scene " .. row
      else
        deferred[#deferred + 1] = row
      end
      sequence = sequence + 1
    end
  end

  assert(#runnable == 42)
  for _ = 1, 2 do
    host.admit_scenes()
    assert(host.rows(false) == table.concat(runnable), "Default admission changed the native scene set or runnable tie order")
    assert(host.rows(true) == table.concat(deferred), "Default admission changed deferred deadlines or tie order")
    assert(host.next_sequence() == sequence)
  end
  return nil
end

local function target_order()
  host.restore("target-order-incomplete", "")
  local deadline, sequence = host.deadline(1, 2, false), host.sequence(1, 2, false)
  assert(deadline > 0 and sequence > 0)
  host.remember()
  assert(not host.dispatch() and host.unchanged() and host.storage_unchanged())

  for count, fixture in ipairs({"target-order-default", "target-order-reversed"}) do
    host.restore(fixture, "")
    assert(host.deadline(1, 2, false) == deadline and host.sequence(1, 2, false) == sequence)
    host.remember()
    assert(host.dispatch() and host.count() == count and host.same_rng())
    assert(host.deadline(1, 2, false) == 0 and host.storage_unchanged())
  end
  host.save()
  host.restore("target-order-reversed", "")
  assert(host.count() == 2 and host.deadline(1, 2, false) == 0 and host.same_rng())
  return nil
end

return {
  target_order = target_order,
  execution = execution,
  admission = admission,
  handler_admission = handler_admission,
  handler_completion = handler_completion,
  compatibility = compatibility,
  shared_completion = function() return completion("scene-admission-default") end,
  legacy_completion = function() return completion("compat-scene-staged") end,
  defaults = defaults,
}
