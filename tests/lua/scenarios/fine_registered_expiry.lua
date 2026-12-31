-- SPDX-License-Identifier: GPL-3.0-or-later

local function expect(path, value)
  local observed = host.value(path)
  assert(observed == tostring(value), path .. " expected " .. tostring(value) .. " but got " .. observed)
end

local function check_successor(path, deadline)
  expect(path .. "/owner", "org.example.fine-dispatch")
  expect(path .. "/name", "extra-expiry")
  expect(path .. "/date", deadline)
end

local function run()
  expect("/0/missions/0", 2)
  expect("/0/events/1/producer", "org.example.fine-dispatch:missions.alternate-followup")
  check_successor("/0/events/0", 186399)
  expect("/0/continued/missions/0", 3)
  expect("/0/continued/events/3/amount", 701)
  check_successor("/0/continued/events/0", 272799)

  expect("/1/continuation_rejected", true)
  expect("/2/error", true)
  return nil
end

return {run = run}
