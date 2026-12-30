-- SPDX-License-Identifier: GPL-3.0-or-later
local dial, status = "lan_radio_frequency", "lan_radio_status"
local delays = {700, 200, 100, 100, 100, 100, 100, 500, 200, 250, 250, 250, 250}
local waiting = "Waiting for a reply..."
local missed = "No receiver answered"

local function tick(ms)
  host.tick(ms)
  local error = host.diagnostic()
  assert(error == "", error)
end

local function advance(first, last)
  for i = first or 1, last or #delays do tick(delays[i] + 1) end
end

local function before_deadline()
  advance(1, #delays - 1)
  tick(delays[#delays] - 1)
  assert(host.caption(status) == waiting)
  return nil
end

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

local body = "messagescreen_message"
local subtitle = "messagescreen_subtitle"
local dispatch = "Dispatch closes at midnight."

local function welcome(development)
  tick(2100)
  local text = host.caption(body)
  assert(host.caption(subtitle) == "Local Area Network" and host.contains(text, "requires a password"))
  assert(not host.contains(text, "Relay frequency") and not host.contains(text, dispatch))
  if development then
    reload("access")
    assert(host.bounds(body, "x") == 72 and host.caption(body) == text, host.diagnostic())
    local button = "fixture_terminal_continue"
    assert(not host.exists("lan_terminal_ok"))
    assert(host.bounds(button, "x") == 310 and host.lan_node() == 1)
    local control = host.control(button)
    reload("bad-entry-button")
    assert(host.modal() and host.contains(host.diagnostic(), "Expected a stationary LAN entry button"))
    host.dismiss()
    assert(host.control(button) == control and host.bounds(button, "x") == 310)
    reload("bad-admission")
    assert(host.modal() and host.contains(host.diagnostic(), "Invalid LAN admission page for terminal"))
    host.dismiss()
    assert(host.control(button) == control and host.caption(body) == text)
    assert(not host.exists("passwordscreen_password"))
  end
  return nil
end

local function enter_terminal(development)
  if development then
    host.key("Keypad Enter", false)
  else
    click("lan_terminal_ok")
  end
  assert(host.exists("passwordscreen_password"))
  return nil
end

local function notes(development)
  local path = host.lan_path()
  if development then
    tick(500)
    local partial = host.caption(body)
    local custom = "Frequency 150.4 GHz"
    assert(#partial > 0 and #partial < #custom and string.sub(custom, 1, #partial) == partial)
    assert(host.bounds("fixture_terminal_continue", "w") == 0)
    reload("bad-access")
    assert(host.modal() and host.contains(host.diagnostic(), "Expected a static label"))
    assert(host.caption(body) == partial and host.bounds(body, "x") == 72)
    host.dismiss()
    tick(1600)
    assert(host.caption(body) == custom)
    reload("original")
    assert(host.bounds(body, "x") == 54 and not host.modal(), host.diagnostic())
  else
    tick(2100)
  end
  local frequencies = "Relay frequency 161.2 GHz\nRelay frequency 176.2 GHz\nRelay frequency 150.4 GHz"
  local suffix = "\n\n" .. frequencies .. "\n\n" .. dispatch
  assert(host.caption(subtitle) == "Access granted" and string.sub(host.caption(body), -#suffix) == suffix)
  assert(host.lan_path() == path and host.lan_node() == 1 and not host.permits("files.list"))
  return nil
end

local function late_frame()
  click("lan_radio_test")
  assert(host.caption(status) == waiting)
  tick(3100)
  assert(host.caption(status) == waiting and host.lan_node() == 3)
  advance(2, #delays - 1)
  tick(delays[#delays])
  assert(host.caption(status) == waiting, "Reply at the exact deadline")
  host.tick(1)
  return nil
end

local function miss()
  click("lan_radio_test", #delays)
  for _ = 1, 2 do
    tick(delays[1] + 1)
    assert(host.caption(status) == missed and host.lan_node() == 3, "A due callback restarted the signal")
  end

  click("lan_radio_test")
  local started = host.milliseconds()
  tick(600)
  reload("radio")
  assert(not host.modal(), host.diagnostic())
  tick(delays[1] - (host.milliseconds() - started))
  assert(host.caption("signal") == "Test signal")
  tick(1)
  tick(12)
  assert(host.caption("signal") == "Test signal")
  tick(1)
  assert(host.caption("signal") == missed and host.lan_node() == 3)
  reload("original")
  assert(host.caption(status) == missed and not host.modal())

  click("lan_radio_test", 3)
  reload("radio")
  host.tick(delays[3] + 1)
  assert(host.modal() and host.contains(host.diagnostic(), "LAN radio timer failed"))
  host.dismiss()
  tick(delays[1] + 1)
  assert(host.caption("signal") == "Ready to transmit" and host.lan_node() == 3)
  reload("original")
  assert(host.caption(status) == "Ready to transmit" and not host.modal())
  return nil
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
  assert(host.caption(status) == waiting and host.caption(dial) == "Frequency 161.1 GHz")
end

local function retune(development)
  tick(delays[1] + 1)
  local first = host.milliseconds()
  if development then replace_pending() end
  click("lan_radio_up_fine")
  assert(host.caption(dial) == "Frequency 161.2 GHz" and host.caption(status) == waiting)
  tick(delays[2] + 1 - (host.milliseconds() - first))
  advance(3)
  return nil
end

local function receiver_region()
  local notice = "fixture_receiver_notice"
  assert(host.exists(notice) and host.bounds(notice, "w") > 0)
  assert(host.caption(notice) == host.caption("messagescreen_subtitle"))
  return nil
end

local function receiver_layout_rollback()
  local node, path = host.lan_node(), host.lan_path()
  local control = host.control(dial)
  advance(1, #delays - 1)
  host.tick(delays[#delays] + 1)
  local diagnostic = host.diagnostic()
  assert(host.contains(diagnostic, "LAN receiver presentation failed"), diagnostic)
  assert(host.lan_node() == node and host.lan_path() == path and host.bounds("lan_title", "w") > 0)
  if host.modal() then host.dismiss() end
  click("lan_title")
  assert(host.control(dial) == control and host.caption(dial) == "Frequency 161.2 GHz")
  assert(host.caption(status) == "Ready to transmit", "Failed receiver layout left a pending signal")

  click("lan_radio_down_fine")
  click("lan_radio_test")
  advance()
  assert(host.lan_node() == node and host.lan_path() == path and host.caption(status) == missed,
         "The retained tuner could not send another signal")
  return nil
end

local function assert_wake(radio_delay)
  local autosave = 1000 - host.milliseconds() % 1000
  local expected = math.min(autosave, radio_delay or autosave)
  local actual = host.wait_timeout()
  local remote = host.remote_delay()
  assert(remote == (radio_delay or -1), "Expected pane wake " .. (radio_delay or -1) .. ", got " .. remote)
  assert(actual == expected, "Expected frontend wake " .. expected .. ", got " .. actual)
end

local function frontend_wake()
  host.frontend_tick(4000)
  if host.modal() then host.dismiss() end
  click("hud_speed 1")
  click("okbutton 0 0 127.0.0.1")
  for _ = 1, 20 do
    if host.exists("linksscreen_link 0") then break end
    host.advance(110)
  end
  assert(host.exists("linksscreen_link 0"), "Saved Links did not open at the gateway: " .. host.diagnostic())
  click("linksscreen_link 0")
  for _ = 1, 24 do
    if host.exists(subtitle) then break end
    host.advance(110)
  end
  assert(host.exists(subtitle), "Radio wake fixture could not dial the LAN")
  click("hud_lanview")
  click("lansystem 2")
  click("lansystem 3")
  click("lan_connect")
  click("hud_speed 0")
  host.frontend_tick(2100)
  if host.modal() then host.dismiss() end
  host.stop_effects()
  assert(host.paused())
  assert_wake()

  click("lan_radio_test")
  assert(host.caption(status) == waiting and host.remote_delay() == delays[1] + 1, "Radio signal did not start")
  local elapsed = 0
  while host.wait_timeout() == 16 and elapsed < 400 do
    host.frontend_tick(16)
    host.stop_effects()
    elapsed = elapsed + 16
  end
  for _, delay in ipairs(delays) do
    assert_wake(delay + 1 - elapsed)
    assert(not host.timeout_redraw(), "Idle pending timer requested a redraw before dispatch")
    host.frontend_tick(delay - elapsed)
    elapsed = 0
    assert_wake(1)
    assert(host.caption(status) == waiting and not host.redraw_requested(),
           "The timer fired at equality")
    host.frontend_tick(1)
    assert(host.redraw_requested() and not host.redraw_requested(), "Timer did not request exactly one redraw")
  end
  assert(host.caption(status) == missed, "Last callback did not update the tuner")
  assert_wake()

  click("lan_radio_test")
  assert(host.remote_delay() == delays[1] + 1)
  click("hud_lanview")
  click("lansystem 2")
  click("lan_connect")
  host.frontend_tick(2100)
  host.stop_effects()
  assert(host.caption(subtitle) == "Internal hub" and not host.redraw_requested(),
         "Replacing the tuner left a redraw request")
  assert_wake()
  return nil
end

local function connect_last_receiver()
  local path = host.lan_path()
  assert(path == "0,2,3,5,8,5" and host.lan_node() == 6)
  click("lan_connect")
  assert(host.lan_node() == 5 and host.lan_path() == path,
         "Connecting to the receiver did not keep its last occurrence")
  return nil
end

return {
  welcome = welcome, enter_terminal = enter_terminal, notes = notes,
  limits = limits, retune = retune, late_frame = late_frame, miss = miss,
  before_deadline = before_deadline, receiver_region = receiver_region, receiver_layout_rollback = receiver_layout_rollback,
  frontend_wake = frontend_wake, connect_last_receiver = connect_last_receiver,
  finish = function()
    advance()
    return nil
  end,
}
