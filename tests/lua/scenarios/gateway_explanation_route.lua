-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  assert(host.screen() == "fixture.explanation" and host.checkpoint_unchanged())
  host.done()
  assert(host.screen() == "gateway.connect" and host.checkpoint_unchanged())
  return nil
end

return {run = run}
