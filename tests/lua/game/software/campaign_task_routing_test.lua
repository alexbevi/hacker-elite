-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("service", "hacker-elite:tasks.campaign-routing", "")
  host.test("defer", "hacker-elite:tasks.campaign-routing", "")
  return nil
end

local function service()
  for _, after_tick in ipairs({false, true}) do
    assert(host.select("faith", false, false, after_tick) == "apply-faith")
    assert(host.select("revelation", false, false, after_tick) == "replace-gateway")
  end
  return nil
end

local function defer()
  for _, kind in ipairs({"faith", "revelation"}) do
    for _, after_tick in ipairs({false, true}) do
      assert(host.select(kind, true, false, after_tick) == "")
      assert(host.select(kind, false, true, after_tick) == "")
    end
  end
  return nil
end

return {cases = cases, service = service, defer = defer}
