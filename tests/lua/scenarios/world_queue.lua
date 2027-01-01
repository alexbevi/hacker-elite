-- SPDX-License-Identifier: GPL-3.0-or-later
local function capacity(date)
  while host.count() < 257 do
    assert(host.insert("security-reset", date))
  end
  local next_sequence = host.next_sequence()
  assert(not host.insert("security-reset", date))
  assert(host.count() == 257 and host.next_sequence() == next_sequence)
end

local function replacement_capacity(deadline)
  assert(host.restore_capacity("small-queue"), "The checkpoint did not fit the selected allowance")
  assert(host.count() <= 16 and host.retained(deadline) ~= "")
  local later = deadline + 60
  while host.count() < 17 do
    assert(host.insert("security-reset", later))
  end
  local rows, sequence = host.active(later), host.next_sequence()
  assert(not host.insert("security-reset", later), "An ordinary event bypassed the selected allowance")
  for _, policy in ipairs({"undersized-queue", "overbooked-queue", "missing-capacity"}) do
    assert(not host.restore_capacity(policy), policy)
    assert(host.count() == 17 and host.active(later) == rows and host.next_sequence() == sequence)
    assert(host.storage_unchanged(), "Rejected restore wrote the checkpoint")
  end
end

local function run()
  local deadline = host.date() + 60
  local first = host.next_sequence()
  assert(host.scene(deadline, 9, 1))
  assert(host.scene(deadline, 1, 2))
  assert(host.scene(deadline, 9, 2))
  local retained = string.format("9:2:%d 1:2:%d 9:1:%d", first + 2, first + 1, first)
  assert(host.retained(deadline) == retained)
  assert(host.insert("security-reset", deadline))
  assert(host.insert("offer-expiry", deadline))
  local active = string.format("offer-expiry:%d security-reset:%d", first + 4, first + 3)
  assert(host.active(deadline) == active)
  host.save()
  capacity(deadline + 60)

  assert(host.restore_placement("defer-opening-placement"), "The pack could not defer a runnable scene")
  assert(host.retained(deadline) == retained and host.active(deadline) == active)
  assert(host.next_sequence() == first + 5 and host.storage_unchanged())
  for _, invalid in ipairs({"force-retained-placement", "omit-scene-placement"}) do
    assert(not host.restore_placement(invalid), invalid)
    assert(host.retained(deadline) == retained and host.active(deadline) == active)
    assert(host.next_sequence() == first + 5 and host.storage_unchanged())
  end

  local promoted = "plot-scene:" .. (first + 1)
  local remaining = string.format("9:2:%d 9:1:%d", first + 2, first)
  host.restore("replacement")
  assert(host.active(deadline) == promoted .. " " .. active and host.retained(deadline) == remaining)
  local sequence = host.next_sequence()
  assert(host.insert("security-reset", deadline))
  assert(host.active(deadline) == "security-reset:" .. sequence .. " " .. promoted .. " " .. active)
  sequence = host.next_sequence()
  assert(host.scene(deadline, 9, 3) and host.retained(deadline) == "9:3:" .. sequence .. " " .. remaining)
  capacity(deadline + 60)
  assert(host.storage_unchanged())

  local selected_order = host.active(deadline)
  assert(not host.restore_unavailable(), "Restored with an unavailable named queue policy")
  assert(host.active(deadline) == selected_order and host.storage_unchanged())

  host.restore("bundled")
  local later = "security-reset:" .. (first + 5)
  assert(host.retained(deadline) == remaining)
  assert(host.active(deadline) == promoted .. " " .. active and host.next_sequence() == first + 5)
  assert(host.insert("security-reset", deadline) and host.active(deadline):sub(-#later) == later)
  assert(host.storage_unchanged())

  host.invalid_retained_policy()
  local before = host.retained(deadline)
  sequence = host.next_sequence()
  assert(not host.scene(deadline + 60, 9, 3))
  assert(host.retained(deadline) == before and host.next_sequence() == sequence)

  assert(host.dispatch_interest() > host.date(), "Due dispatch did not schedule interest again")
  sequence = host.next_sequence()
  assert(host.insert("security-reset", deadline))
  assert(host.insert("offer-expiry", deadline))
  assert(host.active(deadline) == string.format("offer-expiry:%d security-reset:%d", sequence + 1, sequence),
    "Due dispatch lost the named insertion policy")
  assert(host.storage_unchanged())
  replacement_capacity(deadline)
  return nil
end

return {run = run}
