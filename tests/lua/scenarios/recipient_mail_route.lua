-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  assert(host.dispatch("retain-recipient-head") and host.unchanged())
  assert(host.head_id(true) == 1 and host.head_id(false) == 1 and host.pending() == 1)

  assert(host.dispatch("consume-recipient-head"))
  assert(host.head_id(true) == 2 and host.head_id(false) == 0 and host.pending() == 1)

  assert(host.dispatch("ordinary-recipient-head"))
  assert(host.head_id(true) == 2 and host.head_id(false) == 0 and host.pending() == 0)

  host.reset()
  assert(not host.dispatch("invalid-recipient-route") and host.unchanged())
  assert(not host.dispatch("failed-recipient-route") and host.unchanged())
  return nil
end

return { run = run }
