-- SPDX-License-Identifier: GPL-3.0-or-later
local function run(custom_work)
  assert(host.selected_first())
  assert(host.dispatch(24) == "")
  local first_cycle = custom_work and 25 or 100
  assert(host.dispatch(first_cycle) == "CD")
  if custom_work then assert(host.work() == "8 8") end
  assert(host.retired() and host.selected_first())
  assert(host.dispatch(2 * first_cycle) == "DCA")
  if custom_work then assert(host.work() == "8 8 8") end
  assert(host.retired())
  if custom_work then
    assert(not host.change_priority() and host.priority() == 0.25 and not host.active())
    assert(host.dispatch(75) == "")
  end
  return nil
end

return {run = run}
