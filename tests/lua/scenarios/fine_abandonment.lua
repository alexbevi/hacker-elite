-- SPDX-License-Identifier: GPL-3.0-or-later

local function expect(path, value)
  local observed = host.value(path)
  assert(observed == tostring(value), path .. " expected " .. tostring(value) .. " but got " .. observed)
end

local function check_request(path, kind, offset)
  expect(path .. "/kind", kind)
  expect(path .. "/offset", offset)
  expect(path .. "/amount", 501)
  expect(path .. "/name", "PLAYER")
  expect(path .. "/producer", "org.example.fine-dispatch:missions.alternate-followup")
  expect(path .. "/reason", "org.example.fine-dispatch:fine.alternate.reason")
end

local function run()
  expect("/0/score", 4)
  expect("/0/rank", 2)
  expect("/0/subjects/0", "Uplink WARNING")
  expect("/0/subjects/1", "Failure to pay fine")
  check_request("/0/events/0", "gateway-seizure-warning", 200000)
  check_request("/0/events/1", "gateway-seizure", 200001)
  expect("/1/error", true)
  expect("/1/failure", 0)
  return nil
end

return { run = run }
