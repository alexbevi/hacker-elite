-- SPDX-License-Identifier: GPL-3.0-or-later
local function run()
  assert(host.screen() == "report")
  host.click("broken", 3000)
  assert(host.screen() == "report" and host.exists("msgbox_close") and not host.live())
  host.click("msgbox_close", 3100)
  assert(host.exists("read"))

  host.click("read", 3200)
  assert(host.screen() == "appendix" and not host.live())
  assert(host.exists("leave") and not host.exists("read"))
  host.click("leave", 3300)
  assert(host.screen() == "login")
  return nil
end

return { run = run }
