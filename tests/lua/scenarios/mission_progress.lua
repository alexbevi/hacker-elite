-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  assert(host.replay("") and host.systems() == 1 and host.lives() == 17)
  assert(host.save_unchanged(), "Bundled replay wrote the pending checkpoint")
  assert(host.replay("progress-custom") and host.systems() == 3 and host.lives() == 17)
  assert(host.save_unchanged(), "Replacement replay wrote the pending checkpoint")
  assert(not host.replay("progress-out-of-range"), "Out-of-range statistics were accepted")
  assert(host.unchanged() and host.save_unchanged(), "Rejected progress changed the world or saved claim")
  return nil
end

return {run = run}
