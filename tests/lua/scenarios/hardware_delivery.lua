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
    assert(host.deadline(true) == 0 and host.deadline(false) == install)
  end

  warn()
  host.at(install + 1)
  local before = host.record()
  assert(not host.dispatch() and host.record() == before and host.saved() == saved)

  host.restore("hardware-selected-delivery")
  warn()
  host.at(install + 1)
  assert(host.dispatch() and host.pending() == 0 and host.proximity() == 0)
  assert(host.hardware() == hardware and host.balance() == balance + paid)
  assert(host.messages() == messages + orders * 2 and host.saved() == saved)
  assert(host.subject() == "hacker-elite:hardware.market.security-refunded.subject")
  host.at(install + 2)
  assert(host.dispatch() and host.balance() == balance + paid and host.messages() == messages + orders * 2)
  return nil
end

return {run = run}
