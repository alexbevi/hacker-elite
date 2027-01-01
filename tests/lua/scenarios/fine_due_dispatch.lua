-- SPDX-License-Identifier: GPL-3.0-or-later

local daily_kind = "mission-due-check"
local warning_kind = "gateway-seizure-warning"
local seizure_kind = "gateway-seizure"
local day = 86400

local function child(path, key)
  return path .. "/" .. key
end

local function result(name, index)
  return "/" .. name .. "/results/" .. (index or 0)
end

local function expect(path, expected)
  if type(expected) ~= "table" then
    local actual = host.value(path)
    assert(actual == tostring(expected), path .. " expected " .. tostring(expected) .. ", got " .. actual)
    return
  end
  local count = 0
  for key, value in pairs(expected) do
    expect(child(path, type(key) == "number" and key - 1 or key), value)
    count = count + 1
  end
  assert(host.size(path) == count, path .. " has unexpected entries")
end

local function expect_equal(first, second)
  assert(host.equal(first, second), first .. " differs from " .. second)
end

local function integer(path, fallback)
  if host.exists(path) then return assert(tonumber(host.value(path))) end
  return fallback
end

local function event(kind, date, sequence, amount)
  return {kind = kind, date = date, sequence = sequence, amount = amount}
end

local function select_events(path, matches)
  local events, found = child(path, "events"), {}
  for index = 0, host.size(events) - 1 do
    local row = child(events, index)
    if matches(row) then found[#found + 1] = row end
  end
  return found
end

local function daily(path)
  return select_events(path, function(row) return host.value(child(row, "kind")) == daily_kind end)
end

local function requests(path)
  return select_events(path, function(row) return host.exists(child(row, "amount")) end)
end

local function check_events(paths, expected)
  assert(#paths == #expected, "Unexpected number of selected events")
  for index, row in ipairs(paths) do expect(row, expected[index]) end
end

local function check_default_and_custom(name, cadence, expire_all, warning_delay, seizure_delay)
  local cases = "/" .. name .. "/cases"
  for index = 0, host.size(cases) - 1 do
    local fixture = child(cases, index)
    local actual = result(name, index)
    local now = integer(child(fixture, "now"), 100000)
    local deadline = integer(child(fixture, "event"), 99999)
    local missions = child(fixture, "missions")
    local count = host.exists(missions) and host.size(missions) or 0
    local next_sequence, daily_sequence = 3, 2
    local expired, events = {}, {event("loan-interest", 4000000000, 1)}
    for _ = 1, 2 do
      if now <= deadline then break end
      for id = 1, count do
        local mission = child(missions, id - 1)
        if host.exists(child(mission, "due")) and not expired[id]
            and (expire_all or now > integer(child(mission, "due"))) then
          expired[id] = true
          local amount = integer(child(mission, "amount"), 500)
          events[#events + 1] = event(warning_kind, now + warning_delay, next_sequence, amount)
          events[#events + 1] = event(seizure_kind, now + seizure_delay, next_sequence + 1, amount)
          next_sequence = next_sequence + 2
        end
      end
      deadline = deadline + cadence
      daily_sequence, next_sequence = next_sequence, next_sequence + 1
    end
    events[#events + 1] = event(daily_kind, deadline, daily_sequence)
    table.sort(events, function(left, right)
      if left.date ~= right.date then return left.date < right.date end
      return left.sequence < right.sequence
    end)
    local survivors = {}
    for id = 1, count do
      if not expired[id] then survivors[#survivors + 1] = id end
    end
    expect(actual, {
      missions = survivors, events = events, next = next_sequence, world_next = now + 2,
      message_delta = 0, completed = 0, messages = integer(child(actual, "messages")),
      preserves_facts = true,
    })
  end
end

local function check_paired()
  local equal, expired = result("paired"), result("paired", 1)
  expect(child(equal, "missions"), {1, 2, 3, 4})
  check_events(requests(equal), {})
  check_events(daily(equal), {event(daily_kind, 99999, 2), event(daily_kind, 99999, 3)})
  expect(child(expired, "missions"), {3, 4})
  expect(child(expired, "completed"), 0)
  expect(child(expired, "message_delta"), 0)
  local next_sequence = integer(child(equal, "next"))
  check_events(requests(expired), {
    event(warning_kind, 110680, next_sequence, 1000),
    event(warning_kind, 110680, next_sequence + 2, 2000),
    event(seizure_kind, 110800, next_sequence + 1, 1000),
    event(seizure_kind, 110800, next_sequence + 3, 2000),
  })
  check_events(daily(expired), {event(daily_kind, 186399, next_sequence + 4),
                                event(daily_kind, 186399, next_sequence + 5)})
  expect_equal("/legacy-handler/results", "/paired/results")
  expect_equal("/named-only/results", "/paired/results")

  local deferred = result("deferred-handler")
  expect_equal(child(deferred, "missions"), child(equal, "missions"))
  expect(child(deferred, "completed"), 0)
  expect(child(deferred, "message_delta"), 0)
  check_events(requests(deferred), {})
  check_events(daily(deferred), {event(daily_kind, 186444, next_sequence),
                                 event(daily_kind, 186444, next_sequence + 1)})
end

local function check_resume(name, cadence)
  local live = result(name)
  expect_equal(live, result(name, 1))
  local continued = child(live, "continued")
  expect(child(live, "missions"), {1, 2, 3})
  expect(child(continued, "missions"), {3})
  local cursor = daily(live)[1]
  expect(child(cursor, "date"), 99999 + cadence)
  expect(child(daily(continued)[1], "date"), 99999 + 2 * cadence)
  local sequence = integer(child(cursor, "sequence"))
  local ordered = requests(continued)
  assert(#ordered == 4)
  local amounts, offsets = {500, 501, 500, 501}, {1, 3, 2, 4}
  for index, row in ipairs(ordered) do
    expect(child(row, "amount"), amounts[index])
    expect(child(row, "sequence"), sequence + offsets[index])
  end
end

local function check_selected()
  local live, restored = result("selected-rule"), result("selected-rule", 1)
  expect_equal(live, restored)
  expect(child(live, "missions"), {2, 3})
  expect(child(live, "continued/missions"), {3})
  expect(child(daily(live)[1], "date"), 100089)
  expect(child(daily(child(live, "continued"))[1], "date"), 100179)
  expect_equal(result("legacy-immediate"), restored)
  expect_equal(result("legacy-staged"), restored)
  local rolled_back = result("restored-selected-rule-rollback")
  expect(child(rolled_back, "continuation_rejected"), true)
  expect(child(rolled_back, "missions"), {1, 2, 3})
  expect_equal("/selected-flow-after-restore/results", "/named-followup-after-restore/results")
  expect_equal("/legacy-followup-immediate/results", "/named-followup-after-restore/results")
  expect_equal("/legacy-followup-staged/results", "/named-followup-after-restore/results")
end

local function find_text(text, fragment, from)
  for i = from or 1, #text - #fragment + 1 do
    if text:sub(i, i + #fragment - 1) == fragment then return i end
  end
end

local function check_publication()
  local paid = result("mail-first")
  expect(child(paid, "missions"), {})
  expect(child(paid, "completed"), 1)
  expect(child(paid, "message_delta"), 1)
  expect(child(paid, "events/0/kind"), daily_kind)
  expect(child(paid, "events/1/kind"), "loan-interest")
  assert(host.size(child(paid, "events")) == 2, "Mail-first replay queued unexpected effects")
  local mixed = result("mixed-diagnostics")
  expect(child(mixed, "missions"), {})
  expect(child(mixed, "completed"), 1)
  local log = host.value("/mixed-diagnostics/diagnostics")
  local publication = "Fine expiry published "
  local first = assert(find_text(log, publication))
  assert(not find_text(log, publication, first + #publication))
  for _, line in ipairs({"removed=1 legal-requests=2", "Fine expiry committed id=2", "Mission completed id=1"}) do
    assert(find_text(log, line), line)
  end
  assert(not find_text(log, "Mission completed id=2"))

  local full = result("full-assignment-list")
  expect(child(full, "missions"), {})
  expect(child(full, "events/0/kind"), daily_kind)
  expect(child(full, "events/1/kind"), "loan-interest")
  assert(host.size(child(full, "events")) == 2, "Full assignment list queued unexpected effects")
  local continued = result("continued")
  expect(child(daily(continued)[1], "date"), 186399)
  expect(child(daily(child(continued, "continued"))[1], "date"), 359199)
  expect(result("stale"), {stale = true, preserves_facts = true})
end

local function check_run_outcomes()
  local failures = {
    "omitted-check", "partial-expiry", "omitted-original", "duplicate-compatibility",
    "remove-first", "double-followup", "incomplete", "mixed", "drop-enabled-phase",
    "late", "cadence-error", "cadence-same", "empty-check", "child-late",
    "legacy-invalid-cadence", "foreign-rule", "absent-rule", "duplicate-rule",
  }
  for _, name in ipairs(failures) do expect("/" .. name .. "/results", {{error = true}}) end
  expect("/bounds/results", {{error = true}, {error = true}, {error = true}})
  for _, name in ipairs({
    "paired", "legacy-handler", "named-only", "deferred-handler", "mail-first",
    "mixed-diagnostics", "full-assignment-list", "continued", "default-resume", "custom-resume",
    "selected-rule", "legacy-immediate", "legacy-staged", "restored-selected-rule-rollback",
    "named-followup-after-restore", "selected-flow-after-restore", "registered-followup-after-restore",
    "legacy-followup-immediate",
    "legacy-followup-staged", "stable-index-replay", "compacting-index-replay",
  }) do
    for index = 0, host.size("/" .. name .. "/results") - 1 do
      local row = result(name, index)
      if name == "registered-followup-after-restore" and index == 2 then
        expect(row, {error = true})
      else
        expect(child(row, "preserves_facts"), true)
      end
    end
  end
end

local function run()
  check_default_and_custom("default", day, false, 10680, 10800)
  check_default_and_custom("custom", 123, true, 122, 122)
  check_paired()
  check_resume("default-resume", day)
  check_resume("custom-resume", 123)
  check_selected()
  check_publication()
  check_run_outcomes()
  return nil
end

return {run = run}
