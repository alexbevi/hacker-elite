-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:tasks.log-modifier"

local function cases()
  host.test("admission", "hacker-elite:tasks.log-modifier-target", "")
  host.test("retirement", "hacker-elite:tasks.log-modifier-retire", "")
  host.test("work", target, "")
  host.test("replacement", target, "logs-modifier-custom")
  return nil
end

local function admission()
  for _, phase in ipairs({"target", "editing"}) do
    assert(host.target(phase, true))
    assert(not host.target(phase, false))
  end
  for _, phase in ipairs({"working", "finished"}) do
    assert(not host.target(phase, true))
    assert(not host.target(phase, false))
  end
  return nil
end

local function retirement()
  for _, units in ipairs({0, 1, 50}) do
    assert(host.retire(units))
  end
  return nil
end

local function work()
  for _, version in ipairs({1.0, 2.0}) do
    for log_type = -1, 7 do
      assert(host.commit(version, log_type) == 50)
    end
  end
  local vectors = {
    {50, 0, false, false, "idle"},
    {50, 1, false, false, "lost-slot"},
    {50, 50, true, false, "disconnected"},
    {50, 49, true, true, "working"},
    {50, 50, true, true, "apply"},
    {50, 500, true, true, "apply"},
    {1, 1, true, true, "apply"},
  }
  for _, vector in ipairs(vectors) do
    local remaining, units, present, connected, expected = table.unpack(vector)
    assert(host.advance(remaining, units, present, connected) == expected)
  end
  return nil
end

local function replacement()
  for _, version in ipairs({1.0, 2.0}) do
    assert(host.commit(version, 5) == 2)
  end
  assert(host.advance(2, 1, true, true) == "working")
  assert(host.advance(2, 2, true, true) == "apply")
  return nil
end

return {cases = cases, admission = admission, retirement = retirement, work = work, replacement = replacement}
