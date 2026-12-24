-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  host.click("options")
  assert(host.editing())
end

local function replacement()
  open()
  host.click("options.music-enabled")
  host.key("F5")
  assert(not host.exists("options.apply"))
  assert(host.bounds("speaker", 80, 60, 100, 20))
  assert(host.caption("speaker") == "Off")
  host.watch("speaker")
  for _, id in ipairs({"bad-index", "bad-layout"}) do
    host.click(id)
    assert(host.modal() and host.retained("speaker") and host.caption("speaker") == "Off")
    host.key("Return")
    assert(host.modal())
    host.click("msgbox_close")
  end

  host.remove_script()
  host.key("F5")
  assert(host.modal() and host.retained("speaker"))
  host.click("msgbox_close")
  host.click("speaker")
  assert(host.caption("speaker") == "On")
  host.click("speaker")
  host.key("Escape")
  assert(not host.editing())
  open()
  assert(host.caption("speaker") == "On")
  return nil
end

local function footer()
  open()
  assert(host.bounds("options.cancel", 261, 490, 250, 15))
  assert(host.bounds("options.apply", 513, 490, 250, 15))
  return nil
end

local function cancel()
  host.click("options.font-size.next")
  host.click("options.music-enabled")
  host.click("options.cancel")
  assert(not host.editing())
  return nil
end

local function edit()
  host.click("options_text")
  assert(host.caption("options.font-size") == "Standard")
  assert(host.caption("options.music-enabled") == "On")
  for _, field in ipairs({"resolution.next", "font-size.next", "button-animation", "music-enabled", "sound-enabled"}) do
    host.click("options." .. field)
  end
  assert(host.caption("options.resolution") == "1280 x 720")
  assert(host.caption("options.font-size") == "Large")
  return nil
end

local function failed_write()
  host.click("options.apply")
  assert(host.modal() and host.caption("options.font-size") == "Large")
  return nil
end

local function retry()
  host.click("msgbox_close")
  host.click("options.apply")
  assert(not host.editing())
  assert(host.caption("userid_name") == "Agent" and host.caption("userid_code") == "test")
  return nil
end

local function reapply()
  open()
  host.key("Keypad Enter")
  assert(not host.editing())
  return nil
end

local function restart()
  open()
  assert(host.caption("options.button-animation") == "Off")
  assert(host.caption("options.sound-enabled") == "Off")
  assert(host.caption("options.music-enabled") == "Off")
  assert(host.caption("options.font-size") == "Large")
  assert(host.caption("options.resolution") == "1280 x 720")
  return nil
end

return {
  replacement = replacement, footer = footer, cancel = cancel, edit = edit,
  failed_write = failed_write, retry = retry, reapply = reapply, restart = restart,
}
