-- SPDX-License-Identifier: GPL-3.0-or-later
local title, body = "messagescreen_maintitle", "messagescreen_message"
local menu = "menuscreen_maintitle"

local function ok(address)
    return "messagescreen_click 1 " .. address
end

local function internic(name, address)
    host.connect(address, false)
    assert(host.caption(title) == "InterNIC" and host.bounds(ok(address), "w") == 40)
    host.frames(20)
    local text = "Welcome to the Internet Information Center.\n\nUse of this service is free and open to all."
    if name == "catalog" then text = "Centre é public" end
    assert(host.caption(body) == text)
    host.watch(ok(address))
    host.click("worldmap_smallmap")
    host.frames(12)
    host.key("Return", false)
    assert(host.released() and not host.exists("worldmap_close"))
    local browse = "menuscreentext 0 2 " .. address
    assert(host.exists(browse))
    host.frames(12)
    local before = host.record()
    host.click(browse)
    assert(host.exists("linksscreen_close") and host.record() == before and not host.authorized())
    host.click("linksscreen_close")
    host.frames(12)
end

local function bank(name, address)
    host.connect(address, true)
    host.frames(12)
    assert(host.caption(menu) == (name == "named-bank" and "Lua Uplink" or "Uplink"))
    assert(host.caption("menuscreentext 2 2 " .. address) == "Manage Existing Account")
    assert(not host.exists("bank_option0"))
    if name ~= "unknown" then host.proxy(false) end
    host.click("menuscreenimage 3 6 " .. address)
    assert(not host.authorized())
    if host.high_security(address) then
        assert(host.exists("highsecurity_proceed") and not host.modal())
    else
        assert(host.modal())
        host.dismiss()
    end
end

local function visit(name, directory, bank_address)
    internic(name, directory)
    if name ~= "unknown" then host.proxy(true) end
    host.home()
    bank(name, bank_address)
    host.home()
    return nil
end

local function classification(_, directory, bank_address)
    local link = "linksscreen_link " .. host.link(directory)
    local before, source = host.record(), host.control(link)
    host.click(link)
    assert(host.modal() and not host.exists("dialler.number") and host.control(link) == source)
    assert(host.record() == before and not host.connected() and not host.authorized())
    assert(host.contains(host.diagnostic(), "Public service selection failed"))
    host.dismiss()

    host.connect(bank_address, false)
    host.frames(12)
    assert(host.caption(menu) == "Uplink" and not host.authorized())
    host.home()
    return nil
end

local function failed_entry(name, directory, bank_address)
    if name == "private-bank" then
        host.click("linksscreen_link " .. host.link(bank_address))
        host.frames(30)
        assert(not host.connected() and not host.authorized() and not host.security())
        assert(not host.exists(menu) and host.caption(title) == "Failed to establish connection")
    elseif name == "bad-body" then
        local before = host.record()
        host.click("linksscreen_link " .. host.link(directory))
        for i = 1, 30 do
            if not host.exists("dialler.number") then break end
            host.tick(110)
        end
        assert(host.modal() and not host.connected() and host.exists("linksscreen_link 0"))
        assert(host.record() == before)
    else
        assert(name == "bad-image")
        host.connect(directory, false)
        host.frames(20)
        local before, button = host.record(), host.control(ok(directory))
        host.hide_image("menuscreenoption.tif", true)
        host.click(ok(directory))
        assert(host.modal() and host.control(ok(directory)) == button and not host.exists(menu))
        assert(host.record() == before and host.diagnostic() ~= "")
        host.hide_image("menuscreenoption.tif", false)
        host.dismiss()
        host.click(ok(directory))
        host.frames(1)
        assert(host.exists(menu))
    end
    return nil
end

local function blocked_market_destination(address, button, reserved)
    local source, before = host.control(button), host.record()
    host.reserve(reserved)
    host.click(button)
    assert(host.modal() and host.diagnostic() ~= "" and host.control(button) == source)
    assert(host.record() == before and host.destination() == address and not host.authorized())
    host.dismiss()
    host.release(reserved)
end

local function market(name, address)
    host.connect(address, false)
    assert(host.caption(title) == "Stock Market")
    host.click(ok(address))
    host.frames(12)
    local information = "menuscreentext 2 0 " .. address
    local login = "menuscreentext 0 4 " .. address
    local registration = "menuscreentext 1 2 " .. address
    assert(host.caption(information) == "Information")
    assert(host.bounds(login, "y") < host.bounds(registration, "y"))
    assert(host.bounds(registration, "y") < host.bounds(information, "y"))
    host.snapshot()
    blocked_market_destination(address, information, body)
    host.click(information)
    host.frames(20)
    assert(host.caption(title) == "Stock Market" and not host.exists(information))
    assert(host.contains(host.caption(body), "guest as both username and password"))
    assert(host.contains(host.caption(body), "Register an account to trade shares"))
    blocked_market_destination(address, ok(address), menu)
    host.key("Keypad Enter", false)
    host.frames(12)
    assert(host.same_world_except_date() and not host.authorized())
    assert(host.caption(information) == "Information")
    host.click(login)
    return nil
end

local subtitle = "messagescreen_subtitle"
local terminal_text = "Public sign-in is unavailable at this terminal."

local function read_only(address)
  local control = host.control(body)
  local record = host.record()
  for _, key in ipairs({"Return", "Keypad Enter"}) do
    host.key(key, false)
    host.tick(110)
    assert(host.control(body) == control and host.destination() == address)
    assert(not host.authorized() and not host.exists(ok(address)) and not host.exists(menu))
    assert(not host.modal() and host.diagnostic() == "")
  end
  assert(host.record() == record)
end

local function notices(name)
  local custom = name == "custom"
  local sites = {
    {address = custom and "10.20.30.52" or "265.125.767.1", role = "ocp-notice", title = "OCP",
     subtitle = "Remote monitoring", fragment = "fourth directive is classified"},
    {address = "849.23.459.24", role = "sjgames-notice", title = "Steve Jackson Games",
     subtitle = "Seizure notice", fragment = "Secret Service seized this server"},
    {address = "128.185.0.2", role = "uplink-credits", title = "Uplink",
     subtitle = "Development credits", fragment = "93,102 lines"},
  }
  for i, site in ipairs(sites) do
    local address = site.address
    if custom and i > 1 then
      assert(host.role(address) == "")
    else
      assert(host.role(address) == site.role)
      local logs = host.log_count(address)
      host.connect(address, false)
      host.advance(2000)
      assert(host.caption(title) == site.title and host.caption(subtitle) == site.subtitle)
      assert(host.contains(host.caption(body), site.fragment))
      assert(host.log_count(address) > logs)
      read_only(address)
      host.home()
    end
  end
  return nil
end

local function failed_notice(address)
  local links = "linksscreen_link " .. host.link(address)
  local previous, record = host.control(links), host.record()
  host.reserve(subtitle)
  host.click(links)
  for _ = 1, 30 do
    if not host.exists("dialler.number") then break end
    host.tick(110)
  end
  assert(host.modal() and host.diagnostic() ~= "" and host.control(links) == previous)
  assert(not host.connected() and not host.exists(body) and host.record() == record)
  host.dismiss()
  host.release(subtitle)
end

local function reload(manifest)
  host.manifest(manifest)
  host.key("F5", false)
end

local function preview_notice()
  local original, partial, record = host.control(body), host.caption(body), host.record()
  reload("invalid")
  assert(host.modal() and host.contains(host.diagnostic(), "Rejected layout") and not host.exists("partial"))
  assert(host.control(body) == original and host.caption(body) == partial)
  host.dismiss()
  reload("replacement")
  assert(host.caption("bulletin") == partial and not host.exists(body), host.diagnostic())
  host.click("invalid")
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid public welcome destination"))
  assert(not host.authorized() and not host.exists(menu))
  host.dismiss()
  reload("original")
  assert(host.control(body) ~= original and host.caption(body) == partial)
  assert(host.record() == record)
end

local function terminals(name)
  local addresses = {"10.20.30.49", "10.20.30.50"}
  for i, address in ipairs(addresses) do
    local other = addresses[3 - i]
    local logs, other_logs = host.log_count(address), host.log_count(other)
    host.connect(address, false)
    assert(host.caption(title) == "Fixture Company" and host.caption(subtitle) == "Access terminal")
    assert(host.caption(body) == "" and not host.exists(ok(address)))
    host.pause(true)
    host.key("Return", false)
    host.advance(999)
    assert(host.caption(body) == string.sub(terminal_text, 1, #terminal_text // 2))
    if i == 1 and name == "bulletin" then
      preview_notice()
      host.advance(1000)
    else
      host.advance(999)
      assert(host.caption(body) ~= terminal_text)
      host.advance(1)
    end
    assert(host.caption(body) == terminal_text)
    read_only(address)
    host.pause(false)
    read_only(address)
    assert(host.log_count(address) > logs and host.log_count(other) == other_logs)
    host.home()
  end
  if name == "bulletin" then failed_notice(addresses[1]) end
  return nil
end

return {visit = visit, classification = classification, failed_entry = failed_entry, market = market, notices = notices, terminals = terminals}
