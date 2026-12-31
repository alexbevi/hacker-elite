-- SPDX-License-Identifier: GPL-3.0-or-later

local selected = "exchange-selected-delivery"

local function run()
  local disk = host.disk()
  host.restore(selected)
  local order, empty = host.pending(), host.ready()
  local gateway, deadline = host.installed(), host.deadline()
  local balance, messages = host.balance(), host.messages()
  assert(order ~= empty and deadline > 0)

  local function still_paid()
    assert(host.pending() == order and host.deadline() == deadline and host.ready() == empty)
    assert(host.installed() == gateway and host.balance() == balance)
    assert(host.messages() == messages and host.disk() == disk)
  end

  local function reject_at(date)
    host.at(date)
    local before = host.record()
    assert(not host.dispatch() and host.record() == before)
    still_paid()
  end

  host.at(deadline)
  assert(host.dispatch())
  still_paid()
  reject_at(deadline + 1)

  for _, provider in ipairs({"exchange-foreign-delivery", "exchange-invalid-delivery",
                             "exchange-handler-missing-legacy-recipe", "exchange-legacy-flow-no-notice",
                             "exchange-legacy-flow-early-notice", "exchange-legacy-flow-late-error"}) do
    host.restore(provider)
    reject_at(deadline + 2)
  end

  host.restore(selected)
  still_paid()
  host.at(deadline + 2)
  assert(host.dispatch())
  assert(host.pending() == empty and host.deadline() == 0 and host.ready() == order)
  assert(host.installed() == gateway and host.balance() == balance and host.disk() == disk)
  assert(host.messages() == messages + 1 and host.subject_key() == "hacker-elite:gateway.exchange.ready.subject")
  local ready_notice = host.notice()
  host.at(deadline + 3)
  assert(host.dispatch() and host.ready() == order and host.messages() == messages + 1)

  for _, provider in ipairs({"exchange-handler-legacy", "exchange-compat-apply", "exchange-compat-immediate",
                             "exchange-compat-authored", "exchange-compat-staged"}) do
    host.restore(provider)
    still_paid()
    if provider ~= "exchange-handler-legacy" then reject_at(deadline + 1) end
    host.at(deadline + 2)
    assert(host.dispatch() and host.pending() == empty and host.ready() == order)
    assert(host.messages() == messages + 1 and host.notice() == ready_notice)
    assert(host.installed() == gateway and host.balance() == balance and host.disk() == disk)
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

return {run = run, reject_renamed_order = reject_renamed_order, install_proximity = install_proximity}
