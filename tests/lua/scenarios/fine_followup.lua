-- SPDX-License-Identifier: GPL-3.0-or-later

local function expect(path, value)
  local observed = host.value(path)
  assert(observed == tostring(value), path .. " expected " .. tostring(value) .. " but got " .. observed)
end

local function check_request(path, kind, date, amount)
  expect(path .. "/kind", kind)
  expect(path .. "/date", date)
  expect(path .. "/amount", amount)
  expect(path .. "/producer", "org.example.fine-dispatch:missions.alternate-followup")
  expect(path .. "/reason", "org.example.fine-dispatch:fine.alternate.reason")
end

local function run()
  expect("/0/missions/0", 2)
  expect("/0/missions/1", 3)
  expect("/0/events/0/date", 186399)
  check_request("/0/events/1", "gateway-seizure-warning", 300000, 501)
  check_request("/0/events/2", "gateway-seizure", 300001, 501)

  expect("/0/continued/missions/0", 3)
  expect("/0/continued/events/0/date", 272799)
  check_request("/0/continued/events/1", "gateway-seizure-warning", 300000, 501)
  check_request("/0/continued/events/2", "gateway-seizure", 300001, 501)
  check_request("/0/continued/events/3", "gateway-seizure-warning", 386400, 701)
  check_request("/0/continued/events/4", "gateway-seizure", 386401, 701)

  expect("/1/continuation_rejected", true)
  expect("/1/missions/0", 1)
  expect("/1/missions/1", 2)
  expect("/1/missions/2", 3)
  return nil
end

return { run = run }
