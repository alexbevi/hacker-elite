-- SPDX-License-Identifier: GPL-3.0-or-later
local dial, status = "lan_radio_frequency", "lan_radio_status"

local function click(id, count)
  for _ = 1, count or 1 do
    host.mouse(id, true)
    host.mouse(id, false)
  end
end

local function limits()
  assert(host.lan_node() == 3 and host.bounds(dial, "w") > 0)
  assert(host.caption("messagescreen_subtitle") == "Radio relay")
  assert(host.caption(dial) == "Frequency 160.0 GHz")
  host.key("Return", false)
  assert(host.caption(status) == "Ready to transmit", "Paused Return started a signal")

  click("lan_radio_down_coarse", 20)
  click("lan_radio_down_fine")
  assert(host.caption(dial) == "Frequency 140.0 GHz")
  click("lan_radio_up_fine")
  click("lan_radio_down_coarse")
  assert(host.caption(dial) == "Frequency 140.0 GHz")
  click("lan_radio_up_coarse", 40)
  click("lan_radio_down_fine")
  assert(host.caption(dial) == "Frequency 179.9 GHz")
  click("lan_radio_up_fine")
  assert(host.caption(dial) == "Frequency 180.0 GHz")
  click("lan_radio_up_coarse")
  click("lan_radio_up_fine")
  assert(host.caption(dial) == "Frequency 180.9 GHz")
  click("lan_radio_down_coarse", 20)
  assert(host.caption(dial) == "Frequency 160.9 GHz")
  click("lan_radio_down_fine", 9)
  assert(host.caption(dial) == "Frequency 160.0 GHz")
  return nil
end

local function reload(name)
  host.manifest(name)
  host.key("F5", false)
end

local function replace_pending()
  local path = host.lan_path()
  local old = host.control("lan_radio_up_fine")
  host.tick(150)
  host.mouse("lan_radio_up_fine", true)
  reload("radio")
  assert(not host.modal() and not host.exists(dial), host.diagnostic())
  host.mouse("half", false)
  host.activate_retired(old)
  assert(host.bounds("half", "x") == 86 and host.caption("signal") == "Test signal")
  assert(host.caption("dial") == "Relay frequency 161.1 GHz")
  click("half")
  assert(host.caption("dial") == "Relay frequency 161.6 GHz")

  local button = host.control("half")
  reload("bad-radio")
  assert(host.modal() and host.contains(host.diagnostic(), "Missing reply caption"))
  assert(host.control("half") == button and not host.exists("partial"))
  host.dismiss()
  host.key("Return", false)
  assert(host.caption("dial") == "Relay frequency 161.1 GHz")
  reload("original")
  assert(not host.modal() and not host.exists("half") and host.lan_path() == path)
  assert(host.caption(status) == "Waiting for a reply..." and host.caption(dial) == "Frequency 161.1 GHz")
end

local function retune(development)
  if development then replace_pending() end
  click("lan_radio_up_fine")
  assert(host.caption(dial) == "Frequency 161.2 GHz" and host.caption(status) == "Waiting for a reply...")
  return nil
end

return {limits = limits, retune = retune}
