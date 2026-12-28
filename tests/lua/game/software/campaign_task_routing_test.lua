-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("service", "hacker-elite:tasks.campaign-routing", "")
  host.test("defer", "hacker-elite:tasks.campaign-routing", "")
  return nil
end

local function service()
  for _, after_tick in ipairs({false, true}) do
    assert(host.allow("faith", false, false, after_tick))
    assert(host.allow("revelation", false, false, after_tick))
  end
  return nil
end

local function defer()
  for _, kind in ipairs({"faith", "revelation"}) do
    for _, after_tick in ipairs({false, true}) do
      assert(not host.allow(kind, true, false, after_tick))
      assert(not host.allow(kind, false, true, after_tick))
    end
  end
  return nil
end

return {cases = cases, service = service, defer = defer}
