-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  host.proceed(100)
  assert(host.screen() == "login" and not host.session() and host.save_unchanged())
  host.proceed(200)
  assert(host.screen() == "fixture.boot" and host.session())
  return nil
end

return {run = run}
