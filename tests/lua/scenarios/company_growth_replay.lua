-- SPDX-License-Identifier: GPL-3.0-or-later

local function check_company(expected, actual)
  for _, field in ipairs({"size", "growth", "month", "prices"}) do
    assert(host.equal(expected .. "/" .. field, actual .. "/" .. field), actual .. "/" .. field)
  end
end

local function check_saved_queue()
  assert(host.value("/saved/version") == "148")
  local growth_events = 0
  for index = 0, host.size("/saved/events") - 1 do
    local event = "/saved/events/" .. index
    local kind = host.value(event .. "/kind")
    assert(kind ~= "company-growth", "The checkpoint contains a legacy growth row")
    if host.exists(event .. "/pack/name") and host.value(event .. "/pack/name") == "company-growth" then
      assert(kind == "pack-stateless" and host.size(event .. "/pack") == 3)
      assert(host.value(event .. "/pack/owner") == "hacker-elite")
      assert(host.value(event .. "/pack/payload") == "")
      growth_events = growth_events + 1
    end
  end
  assert(growth_events == 1, "The checkpoint should contain one growth event")
end

local function run()
  assert(host.equal("/expected/seed", "/actual/seed"), "Company growth shifted the draw tape")
  assert(host.equal("/expected/next", "/actual/next"), "Growth scheduled from the wrong deadline")
  local companies = {}
  for index = 0, host.size("/actual/companies") - 1 do
    local path = "/actual/companies/" .. index
    companies[host.value(path .. "/name")] = path
  end
  for index = 0, host.size("/expected/companies") - 1 do
    local expected = "/expected/companies/" .. index
    local name = host.value(expected .. "/name")
    local actual = assert(companies[name], "Missing stock history for " .. name)
    check_company(expected, actual)
  end
  if host.exists("/saved") then check_saved_queue() end
  return nil
end

return {run = run}
