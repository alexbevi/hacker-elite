-- SPDX-License-Identifier: GPL-3.0-or-later
local function run()
  assert(host.selected_first())
  assert(host.dispatch(100) == "CD")
  assert(host.retired() and host.selected_first())
  assert(host.dispatch(200) == "DCA")
  assert(host.retired())
  return nil
end

return {run = run}
