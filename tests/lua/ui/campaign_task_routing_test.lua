-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("service", "hacker-elite:campaign-task-routing", "")
  host.test("defer", "hacker-elite:campaign-task-routing", "")
  return nil
end

local function service()
  for _, after_tick in ipairs({false, true}) do
    assert(host.step_state_flags("handle", "faith", false, false, after_tick) == "apply-faith-tick")
    assert(host.step_state_flags("handle", "revelation", false, false, after_tick) == "check-revelation-reset")
  end
  return nil
end

local function defer()
  for _, kind in ipairs({"faith", "revelation"}) do
    for _, after_tick in ipairs({false, true}) do
      assert(host.step_state_flags("handle", kind, true, false, after_tick) == "")
      assert(host.step_state_flags("handle", kind, false, true, after_tick) == "")
    end
  end
  return nil
end

return {cases = cases, service = service, defer = defer}
