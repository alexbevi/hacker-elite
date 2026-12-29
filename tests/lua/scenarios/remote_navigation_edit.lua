-- SPDX-License-Identifier: GPL-3.0-or-later

local address = "128.185.0.4"
local console = "menuscreentext 2 5 " .. address
local files = "fileserverscreen_file 0"
local prompt = "console_typehere"

local function cases()
  host.scenario("remote-navigation", "en", "", "", "", 12345, false)
  return nil
end

local function click(id)
  host.mouse(id, true)
  host.mouse(id, false)
end

local function run()
  host.fixed_sites()
  host.set("speed", 1)
  host.save()
  return nil
end

local function resume()
  assert(host.fact("connected") == 0 and host.principal() == "")
  click("okbutton 0 0 127.0.0.1")
  host.advance(1000)
  click("linksscreen_link " .. host.link(address))
  for _ = 1, 15 do
    if not host.exists("dialler.number") then break end
    host.tick(110)
  end
  click("messagescreen_click 1 " .. address)
  click("useridscreen_name")
  host.text_input("admin")
  host.key("Tab", false)
  host.text_input("rosebud")
  click("useridscreen_proceed")
  assert(host.destination() == address and host.principal() == "admin")

  host.tick(1000)
  local saved, epoch = host.disk(), host.fact("access")
  click(console)
  local diagnostic = host.diagnostic()
  assert(diagnostic == "", diagnostic)
  assert(not host.modal() and not host.exists(console), "Remote page did not replace its menu")
  assert(host.principal() == "admin" and host.fact("access") == epoch)
  assert(host.exists(files) ~= host.exists(prompt), "Expected one published remote page")
  host.present_checkpoint(host.exists(files) and "files" or "console")
  assert(host.disk() == saved)
  return nil
end

return { cases = cases, run = run, resume = resume }
