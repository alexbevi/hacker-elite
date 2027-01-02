-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  host.restore("hardware-invalid-delivery")
  local saved, queue = host.saved(), host.queue()
  local hardware, balance, paid = host.hardware(), host.balance(), host.paid()
  local warning, install = host.deadline(true), host.deadline(false)
  local orders, messages = host.pending() // 2, host.messages()
  assert(orders > 1 and warning > 0 and install > warning and paid > 0)

  local function warn()
    assert(host.queue() == queue and host.saved() == saved)
    host.at(warning)
    assert(host.dispatch() and host.pending() == orders * 2 and host.messages() == messages)
    host.at(warning + 1)
    assert(host.dispatch() and host.pending() == orders and host.messages() == messages + orders)
    assert(host.proximity() == orders * 2 and host.balance() == balance and host.hardware() == hardware)
    assert(host.subject() == "hacker-elite:hardware.market.warning.subject")
    assert(host.sender() == "Uplink Corporation")
    assert(host.deadline(true) == 0 and host.deadline(false) == install)
  end

  warn()
  host.at(install + 1)
  local before = host.record()
  assert(not host.dispatch() and host.record() == before and host.saved() == saved)

  host.restore("hardware-invalid-refund")
  warn()
  host.at(install + 1)
  before = host.record()
  assert(not host.dispatch() and host.record() == before and host.saved() == saved)

  local function check_refunds(expected_messages)
    assert(host.dispatch() and host.pending() == 0 and host.proximity() == 0)
    assert(host.hardware() == hardware and host.balance() == balance + paid)
    assert(host.messages() == expected_messages and host.saved() == saved)
    assert(host.subject() == "hacker-elite:hardware.market.security-refunded.subject")
    assert(host.sender() == "Uplink Corporation")
    host.at(install + 2)
    assert(host.dispatch() and host.balance() == balance + paid and host.messages() == expected_messages)
  end

  host.restore("hardware-legacy-refund")
  warn()
  host.at(install + 1)
  check_refunds(messages + orders * 2)

  for _, pack in ipairs({"hardware-compat-apply", "hardware-compat-immediate", "hardware-compat-staged"}) do
    host.restore(pack)
    warn()
    host.at(install + 1)
    if pack == "hardware-compat-immediate" then
      host.fill_inbox(257 - orders)
      before = host.record()
      assert(not host.dispatch() and host.record() == before and host.saved() == saved)
      host.delete_last_mail()
      check_refunds(256)
    else
      check_refunds(messages + orders * 2)
    end
  end

  host.restore("hardware-compat-invalid")
  warn()
  host.at(install + 1)
  before = host.record()
  assert(not host.dispatch() and host.record() == before and host.saved() == saved)

  for _, pack in ipairs({"hardware-legacy-flow-omitted", "hardware-legacy-flow-late"}) do
    host.restore(pack)
    host.at(warning + 1)
    before = host.record()
    assert(not host.dispatch() and host.record() == before and host.saved() == saved)
  end

  host.restore("hardware-selected-delivery")
  warn()
  host.at(install + 1)
  host.fill_inbox(257 - orders)
  before = host.record()
  assert(not host.dispatch() and host.record() == before and host.saved() == saved)
  host.delete_last_mail()
  check_refunds(256)

  host.restore("hardware-duplicate-identity")
  warn()
  host.at(install + 1)
  before = host.record()
  assert(not host.dispatch() and host.record() == before and host.saved() == saved)

  local function check_default_drivers(pack, full, release, sensor, size, version)
    host.restore(pack)
    warn()
    if full then host.fill_storage() end
    local files = host.file_bank()
    host.at(install + 1)
    assert(host.dispatch() and host.pending() == 0 and host.security_devices() == 2)
    assert(host.driver_count(release, size, version) == (full and 0 or 1))
    assert(host.driver_count(sensor, size, version) == (full and 0 or 1))
    if full then assert(host.file_bank() == files) end
    assert(host.messages() == messages + orders * 2 and host.saved() == saved)
    return host.hardware()
  end

  local defaults = "hardware-default-driver-delivery"
  local legacy = "hardware-legacy-driver-delivery"
  for _, full in ipairs({false, true}) do
    assert(check_default_drivers(defaults, full, "Gateway_Nuke", "Motion_Sensor", 1, 1.0) ==
           check_default_drivers(legacy, full, "Gateway_Nuke", "Motion_Sensor", 1, 1.0))
  end
  local function check_selected_descriptor(pack)
    return check_default_drivers(pack, false, "Selected_Release", "Selected_Sensor", 2, 1.5)
  end
  local described = check_selected_descriptor(defaults .. "-with-descriptor")
  assert(described == check_selected_descriptor(legacy .. "-with-descriptor"))
  assert(described == check_selected_descriptor("hardware-selected-driver-descriptor"))
  host.reopen_delivery()
  assert(host.driver_count("Selected_Release", 2, 1.5) == 1)
  assert(host.driver_count("Selected_Sensor", 2, 1.5) == 1)

  host.restore("hardware-foreign-driver-descriptor")
  warn()
  host.at(install + 1)
  local before_foreign = host.record()
  assert(not host.dispatch() and host.record() == before_foreign and host.saved() == saved)

  local function check_drivers(full)
    host.restore("hardware-driver-delivery")
    warn()
    if full then host.fill_storage() end
    local files = host.file_bank()
    host.at(install + 1)
    assert(host.dispatch() and host.pending() == 0 and host.security_devices() == 2)
    assert(host.has_device("Pack Explosives") and host.has_device("Pack Sensor"))
    assert(host.driver_count("Pack_Release_Driver", 2, 1.5) == (full and 0 or 1))
    assert(host.driver_count("Pack_Motion_Driver", 2, 1.5) == (full and 0 or 1))
    if full then assert(host.file_bank() == files) end
    assert(host.messages() == messages + orders * 2 and host.saved() == saved)
    local balance = host.balance()
    if not full then
      host.reopen_delivery()
      assert(host.has_device("Pack Explosives") and host.has_device("Pack Sensor"))
      assert(host.release_gateway("Pack_Release_Driver", 1.5) == "replaced")
    end
    return balance
  end

  local fitted_balance = check_drivers(false)
  assert(check_drivers(true) == fitted_balance)

  check_default_drivers("replacement-spare", false, "Gateway_Nuke", "Motion_Sensor", 1, 1.0)
  assert(host.release_gateway("Gateway_Nuke", 1.0) == "replaced")
  assert(host.gateway_definition() == "Gateway SPARE       " and host.saved() == saved)

  check_default_drivers("replacement-invalid", false, "Gateway_Nuke", "Motion_Sensor", 1, 1.0)
  local hardware = host.hardware()
  assert(host.release_gateway("Gateway_Nuke", 1.0) == "rejected")
  assert(host.hardware() == hardware and host.saved() == saved)
  return nil
end

local function notice_replay()
  host.restore("")
  local saved, queue = host.saved(), host.queue()
  local warning, install = host.deadline(true), host.deadline(false)
  local orders, messages = host.pending() // 2, host.messages()

  local function replay_notices(pack, warning_subject, sender)
    host.restore(pack)
    local seed = host.rng()
    sender = sender or "Uplink Corporation"
    assert(host.saved() == saved and host.queue() == queue)
    host.at(warning + 1)
    assert(host.dispatch() and host.messages() == messages + orders)
    assert(host.subject() == warning_subject and host.sender() == sender)
    local warnings = host.delivery_notices(messages)
    host.at(install + 1)
    assert(host.dispatch() and host.pending() == 0 and host.messages() == messages + orders * 2)
    assert(host.saved() == saved and host.rng() == seed and host.sender() == sender)
    local installations = host.delivery_notices(messages + orders)
    local delivered = host.delivery_notices(messages)
    host.reopen_delivery()
    assert(host.delivery_notices(messages) == delivered and host.pending() == 0)
    return warnings, installations, host.hardware(), host.proximity(), host.balance()
  end
  local function compare_notices(first_pack, second_pack, subject, sender)
    local first = table.pack(replay_notices(first_pack, subject, sender))
    local second = table.pack(replay_notices(second_pack, subject, sender))
    for index = 1, first.n do
      assert(first[index] == second[index])
    end
  end
  local market = "hacker-elite:hardware.market."
  compare_notices("", "install-handler-legacy", market .. "warning.subject")
  compare_notices("hardware-notice-override", "hardware-legacy-notice-override", market .. "installed.subject")

  compare_notices("hardware-authored-sender", "hardware-selected-notice", market .. "warning.subject", "Pack Hardware Service")

  for _, pack in ipairs({"hardware-invalid-notice", "hardware-invalid-sender", "hardware-foreign-notice"}) do
    host.restore(pack)
    host.at(warning + 1)
    local before = host.record()
    assert(not host.dispatch() and host.record() == before and host.saved() == saved)
  end
  return nil
end

local function driver_placement()
  local function open(pack)
    host.restore(pack)
    local saved = host.saved()
    local install = host.deadline(false)
    host.at(host.deadline(true) + 1)
    assert(host.dispatch())
    host.grow_storage(32)
    host.fill_storage()
    host.remove_storage_filler()
    host.at(install + 1)
    return saved, host.queue(), host.file_bank(), host.messages()
  end

  local saved, queue, files, messages = open("")
  local orders = host.pending()
  assert(host.dispatch() and host.pending() == 0 and host.security_devices() == 2)
  assert(host.driver_count("Motion_Sensor", 1, 1.0) == 1)
  assert(host.driver_count("Gateway_Nuke", 1, 1.0) == 0)
  assert(host.messages() == messages + orders and host.saved() == saved)
  local notices, balance = host.delivery_notices(messages), host.balance()

  local replacement_save, replacement_queue, replacement_files = open("hardware-required-driver")
  assert(replacement_save == saved and replacement_queue == queue and replacement_files == files)
  local before = host.record()
  assert(not host.dispatch(), "Required placement accepted a delivery with only one free slot")
  assert(host.record() == before and host.saved() == saved, "Failed placement published part of the batch")
  host.remove_storage_filler()
  assert(host.dispatch() and host.pending() == 0 and host.security_devices() == 2)
  assert(host.driver_count("Motion_Sensor", 1, 1.0) == 1)
  assert(host.driver_count("Gateway_Nuke", 1, 1.0) == 1)
  assert(host.delivery_notices(messages) == notices and host.balance() == balance and host.saved() == saved)
  return nil
end

local function partial_refunds()
  host.restore("hardware-partial-overcharge")
  local saved, hardware = host.saved(), host.hardware()
  local install, orders, messages = host.deadline(false), host.pending() // 2, host.messages()
  local balance, paid = host.balance(), host.paid()
  host.at(install + 1)
  local before = host.record()
  assert(not host.dispatch() and host.record() == before and host.saved() == saved)

  host.restore("hardware-partial-refund")
  host.at(install + 1)
  assert(host.dispatch() and host.pending() == 0 and host.proximity() == 0)
  assert(host.hardware() == hardware and host.balance() == balance + paid - orders)
  assert(host.messages() == messages + orders * 2 and host.saved() == saved)
  assert(host.subject() == "hacker-elite:hardware.market.partially-refunded.subject")
  local notice = host.body()
  local refund_text = "Part of your payment has been credited back to your account."
  assert(notice:sub(-#refund_text) == refund_text)
  host.reopen_delivery()
  assert(host.pending() == 0 and host.balance() == balance + paid - orders and host.body() == notice)
  host.at(install + 2)
  assert(host.dispatch() and host.balance() == balance + paid - orders and host.messages() == messages + orders * 2)

  for _, provider in ipairs({"hardware-refund-policy-invalid", "hardware-foreign-refund-policy"}) do
    host.restore(provider)
    host.at(install + 1)
    before = host.record()
    assert(not host.dispatch() and host.record() == before and host.saved() == saved)
  end

  for _, provider in ipairs({"hardware-refund-policy", "hardware-refund-policy-legacy", "hardware-selected-refund-policy"}) do
    host.restore(provider)
    host.at(install + 1)
    assert(host.dispatch() and host.pending() == 0)
    assert(host.hardware() == hardware and host.balance() == balance + paid - orders)
    assert(host.messages() == messages + orders * 2 and host.saved() == saved)
    assert(host.subject() == "hacker-elite:hardware.market.partially-refunded.subject")
    host.reopen_delivery()
    assert(host.pending() == 0 and host.balance() == balance + paid - orders and host.body() == notice)
  end
  return nil
end

local function driver_slot_selection()
  local function prepare(pack)
    host.restore(pack)
    local saved, queue = host.saved(), host.queue()
    local deadline = host.deadline(false)
    host.at(host.deadline(true) + 1)
    assert(host.dispatch())
    host.grow_storage(32)
    assert(host.file_at(30) == "" and host.file_at(31) == "")
    host.at(deadline + 1)
    return saved, queue
  end

  local saved, queue = prepare("hardware-default-driver-delivery")
  local free = {}
  for slot = 0, 31 do
    if host.file_at(slot) == "" then free[#free + 1] = slot end
  end
  assert(#free > 2 and host.dispatch() and host.pending() == 0, "Default driver delivery did not finish")
  assert(host.file_at(free[1]) == "Motion_Sensor" and host.file_at(free[2]) == "Gateway_Nuke",
    "Bundled rule did not choose the first free slots in delivery order")
  local rng = host.rng()

  for _, pack in ipairs({"hardware-last-driver-slot", "hardware-selected-driver-slot"}) do
    local replacement_save, replacement_queue = prepare(pack)
    assert(replacement_save == saved and replacement_queue == queue)
    assert(host.dispatch() and host.pending() == 0 and host.rng() == rng)
    assert(host.file_at(31) == "Motion_Sensor" and host.file_at(30) == "Gateway_Nuke",
      "Replacement ignored a slot consumed by an earlier delivery")
    host.reopen_delivery()
    assert(host.pending() == 0 and host.rng() == rng)
    assert(host.file_at(31) == "Motion_Sensor" and host.file_at(30) == "Gateway_Nuke")
  end

  prepare("hardware-invalid-driver-slot")
  local before = host.record()
  assert(not host.dispatch() and host.record() == before and host.saved() == saved)
  return nil
end

local function reject_renamed_orders()
  for _, warning in ipairs({true, false}) do
    host.restore("install-handler-legacy")
    local deadline = host.deadline(warning)
    assert(deadline > 0)
    if not warning then
      host.at(host.deadline(true) + 1)
      assert(host.dispatch(), "Original warning failed before the installation check")
    end
    host.rename_hardware_event(warning)
    host.at(deadline + 1)
    local before, saved = host.record(), host.saved()
    assert(not host.dispatch() and host.record() == before and host.saved() == saved,
           "Renamed hardware event changed the paid order or save")
  end
  return nil
end

return {
  run = run,
  notice_replay = notice_replay,
  partial_refunds = partial_refunds,
  driver_placement = driver_placement,
  driver_slot_selection = driver_slot_selection,
  reject_renamed_orders = reject_renamed_orders,
}
