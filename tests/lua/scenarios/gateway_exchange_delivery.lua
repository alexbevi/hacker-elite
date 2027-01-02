-- SPDX-License-Identifier: GPL-3.0-or-later

local selected = "exchange-selected-delivery"

local function checkpoint()
  host.restore(selected)
  local saved = {
    disk = host.disk(), order = host.pending(), empty = host.ready(),
    gateway = host.installed(), deadline = host.deadline(),
    balance = host.balance(), messages = host.messages(), random = host.random(),
  }
  assert(saved.order ~= saved.empty and saved.deadline > 0)
  return saved
end

local function still_paid(saved)
  assert(host.pending() == saved.order and host.deadline() == saved.deadline and host.ready() == saved.empty)
  assert(host.installed() == saved.gateway and host.balance() == saved.balance)
  assert(host.messages() == saved.messages and host.disk() == saved.disk)
  assert(host.random() == saved.random, "Pending Gateway delivery advanced the RNG")
end

local function reject_at(saved, date)
  host.at(date)
  local before = host.record()
  assert(not host.dispatch() and host.record() == before)
  still_paid(saved)
end

local function deliver(saved, sender)
  still_paid(saved)
  host.at(saved.deadline + 2)
  assert(host.dispatch())
  assert(host.pending() == saved.empty and host.deadline() == 0 and host.ready() == saved.order)
  assert(host.installed() == saved.gateway and host.balance() == saved.balance and host.disk() == saved.disk)
  assert(host.messages() == saved.messages + 1 and host.subject_key() == "hacker-elite:gateway.exchange.ready.subject")
  assert(host.sender() == sender)
  assert(host.random() == saved.random, "Ready Gateway delivery advanced the RNG")
end

local function reject_deliveries()
  local saved = checkpoint()
  host.at(saved.deadline)
  assert(host.dispatch())
  still_paid(saved)
  reject_at(saved, saved.deadline + 1)
  for _, provider in ipairs({"exchange-foreign-delivery", "exchange-invalid-delivery",
                             "exchange-invalid-sender", "exchange-foreign-sender", "exchange-compat-invalid-policy-sender",
                             "exchange-handler-missing-legacy-recipe", "exchange-legacy-flow-no-notice",
                             "exchange-legacy-flow-early-notice", "exchange-legacy-flow-late-error"}) do
    host.restore(provider)
    reject_at(saved, saved.deadline + 2)
  end
  return nil
end

local function run()
  local saved = checkpoint()
  host.restore("")
  deliver(saved, "Uplink Corporation")
  local ready_notice = host.notice()
  host.restore("exchange-custom-sender")
  deliver(saved, "Gateway Service")
  assert(host.saved_sender() == "Gateway Service")
  assert(host.notice() == ready_notice)
  for _, provider in ipairs({"exchange-selected-sender", "exchange-policy-sender", "exchange-compat-policy-sender"}) do
    host.restore(provider)
    deliver(saved, "Gateway Service")
    assert(host.saved_sender() == "Gateway Service")
    assert(host.notice() == ready_notice)
  end
  host.restore(selected)
  deliver(saved, "Uplink Corporation")
  assert(host.notice() == ready_notice)
  host.at(saved.deadline + 3)
  assert(host.dispatch() and host.ready() == saved.order and host.messages() == saved.messages + 1)
  return nil
end

local function run_legacy()
  local saved = checkpoint()
  host.restore("")
  deliver(saved, "Uplink Corporation")
  local ready_notice = host.notice()
  for _, provider in ipairs({"exchange-handler-legacy", "exchange-compat-apply", "exchange-compat-immediate",
                             "exchange-compat-authored", "exchange-compat-staged"}) do
    host.restore(provider)
    if provider ~= "exchange-handler-legacy" then reject_at(saved, saved.deadline + 1) end
    deliver(saved, "Uplink Corporation")
    assert(host.notice() == ready_notice)
  end
  return nil
end

local function reject_renamed_order()
  host.restore(selected)
  local disk, deadline = host.disk(), host.deadline()
  local empty, gateway, messages = host.ready(), host.installed(), host.messages()
  host.rename_exchange_event()
  host.at(deadline + 2)
  local renamed = host.record()
  assert(not host.dispatch() and host.record() == renamed, "A renamed event delivered the paid exchange")
  assert(host.ready() == empty and host.installed() == gateway and host.messages() == messages and host.disk() == disk)
  return nil
end

local function install_proximity()
  local provider = "exchange-install-proximity"
  assert(host.restore_install(provider))
  assert(host.proximity() == 9 and host.same_installation(), "Replacement changed more than the new proximity")
  assert(host.install_save_unchanged(), "Preparation wrote the Ready save")

  assert(not host.restore_install("exchange-install-proximity-invalid"), "Out-of-range proximity was accepted")
  assert(host.install_save_unchanged(), "Rejected installation changed the Ready save")
  assert(host.restore_install(provider) and host.proximity() == 9 and host.same_installation(),
         "The same order could not be retried after rejection")
  return nil
end

local function install_removal_rule()
  assert(not host.restore_install("exchange-install-removal-foreign"), "A foreign composer was accepted")
  assert(host.install_save_unchanged(), "Rejected notice selection changed the Ready save")

  assert(host.restore_install("exchange-install-removal-rule"), "The Ready installation could not be retried")
  assert(host.same_hardware_and_rng(), "The selected notice changed installed hardware or RNG")
  assert(host.removal_producer() == "org.example.flow:removals", "The removal mail lost its catalog authority")
  assert(host.removal_items() == "cpu,cpu,memory,security,security,security", "Removed hardware order changed")
  assert(host.install_save_unchanged(), "Successful preparation changed the Ready save")
  return nil
end

return {
  run = run, reject_deliveries = reject_deliveries, run_legacy = run_legacy, reject_renamed_order = reject_renamed_order,
  install_proximity = install_proximity, install_removal_rule = install_removal_rule,
}
