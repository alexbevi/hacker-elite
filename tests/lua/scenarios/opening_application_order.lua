-- SPDX-License-Identifier: GPL-3.0-or-later

local function check_order(name, order)
  local path = "/" .. name
  local failure = host.value(path .. "/failure")
  assert(failure == "", failure)
  assert(host.value(path .. "/checkpoint_unchanged") == "true", path)
  assert(host.value(path .. "/rng_unchanged") == "true", path)

  local events = path .. "/queue/events"
  assert(host.size(events) == #order, path)
  for index, event in ipairs(order) do
    local row = events .. "/" .. (index - 1)
    assert(host.value(row .. "/pack/name") == event, row)
    assert(host.equal(row .. "/date", "/date"), row)
    assert(tonumber(host.value(row .. "/sequence")) == index, row)
  end
end

local function run()
  check_order("default", {"loan-interest", "offer-expiry"})
  check_order("reverse", {"offer-expiry", "loan-interest"})
  assert(host.value("/reverse/restored") == "true", "Restore changed the selected order")

  for name, diagnostic in pairs({
    v1 = "Opening requests must apply in registration order",
    duplicate = "Opening request was already applied",
    omitted = "Opening queue flow omitted requests",
  }) do
    local path = "/" .. name
    local failure = host.value(path .. "/failure")
    assert(failure == diagnostic, failure)
    assert(host.value(path .. "/checkpoint_unchanged") == "true", path)
  end
  return nil
end

return {run = run}
