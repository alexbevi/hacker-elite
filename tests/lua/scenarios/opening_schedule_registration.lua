-- SPDX-License-Identifier: GPL-3.0-or-later

local function assert_schedule(expiry_delay)
  local date = host.date()
  local expected = string.format("loan-interest:%d:1 offer-expiry:%d:2", date, date + expiry_delay)
  assert(host.events() == expected, host.events())
  assert(host.disabled_phase(), "Selected registration enabled the fine-check phase")
end

local function run()
  host.prepare_new()
  assert_schedule(90)

  host.save(false)
  assert(host.reopen(true) == "")
  assert_schedule(120)
  assert(host.disk_unchanged(), "Preparing an unknown restored phase wrote the save")

  host.save(true)
  assert(host.reopen(true) == "")
  assert_schedule(120)
  assert(host.disk_unchanged(), "Reopening a known phase wrote the save")

  assert(host.reopen(false) ~= "", "A late error accepted staged opening events")
  assert_schedule(120)
  assert(host.disk_unchanged(), "Failed registration changed the save")
  return nil
end

return {run = run}
