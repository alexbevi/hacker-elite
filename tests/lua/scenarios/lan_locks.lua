-- SPDX-License-Identifier: GPL-3.0-or-later
local subtitle, body = "messagescreen_subtitle", "messagescreen_message"
local ok, enable, disable = "lan_authentication_ok", "lan_enable_locks", "lan_disable_locks"
local bridge_enable, bridge_disable = "lan_enable_bridge", "lan_disable_bridge"
local custom_enable, custom_disable = "fixture_close_locks", "fixture_open_locks"
local welcome_text = "This server controls access to linked parts of the LAN. Verify your credentials to operate its locks."
local grant_text = "You have access to the locks assigned to this server."

local function visible(id)
  return host.exists(id) and host.bounds(id, "w") > 0
end

local function controls(dialog, authorized)
  assert(visible(ok) == not dialog)
  assert((visible(enable) or visible(custom_enable)) == dialog)
  assert((visible(disable) or visible(custom_disable)) == dialog)
  assert(host.can_operate_locks() == authorized and not host.permits("files.list"))
end

local function reload_layout(name)
  local path = host.lan_path()
  host.manifest(name)
  host.key("F5", false)
  assert(host.lan_path() == path)
end

local function reload(name)
  reload_layout(name)
  local errors = {
    ["bad-access"] = "Expected a static label",
    ["bad-entry-button"] = "Expected a stationary LAN entry button",
  }
  if errors[name] then
    assert(host.modal() and host.contains(host.diagnostic(), errors[name]))
    host.dismiss()
  else
    assert(not host.modal(), host.diagnostic())
    local default_layout = name == "original" or name == "extra-entry-button"
    assert(host.bounds(body, "x") == (default_layout and 54 or 72))
  end
end

local function returned()
  assert(host.lan_node() == 25 and host.caption(subtitle) == "Local Area Network")
  assert(host.caption(body) == "")
  controls(false, false)
  return nil
end

local function welcome(development)
  returned()
  host.tick(500)
  local shown = host.caption(body)
  assert(#shown > 0 and #shown < #welcome_text and string.sub(welcome_text, 1, #shown) == shown)
  if development then
    reload("access")
    local faster = host.caption(body)
    assert(host.caption(subtitle) == "Internal hub" and #faster >= 2 * #shown)
    controls(false, false)
    reload("bad-access")
    assert(host.caption(body) == faster)
    reload("original")
    assert(host.caption(subtitle) == "Local Area Network" and #host.caption(body) <= #shown + 1)
  end
  host.tick(1500)
  assert(host.caption(body) == welcome_text)
  controls(false, false)
  return nil
end

local function authenticate_with_extra_control()
  local node, path = host.lan_node(), host.lan_path()
  reload("extra-entry-button")
  assert(visible(ok) and visible("fixture_locks") and not host.can_operate_locks())
  host.mouse("fixture_locks", true)
  host.mouse("fixture_locks", false)
  assert(not host.modal() and not host.can_operate_locks() and not host.exists("highsecurity_proceed"))
  assert(host.lan_node() == node and host.lan_path() == path)

  host.key("Return", false)
  assert(host.exists("highsecurity_proceed"), host.diagnostic())
  assert(not host.can_operate_locks() and host.lan_node() == node and host.lan_path() == path)
  return nil
end

local function dialog(authorized)
  assert(host.caption(subtitle) == "LAN lock controls" and host.caption(body) == grant_text)
  controls(true, authorized)
end

local function check_replacement(first, second)
  assert(not host.exists(first) and not host.exists(second))
  local control = host.control(custom_disable)
  assert(host.bounds(custom_enable, "x") == 72 and host.bounds(custom_disable, "x") == 72)
  reload("bad-entry-button")
  assert(host.control(custom_disable) == control and host.bounds(custom_disable, "x") == 72)
end

local function granted(development)
  dialog(true)
  if development then
    reload("access")
    assert(host.caption(subtitle) == "Internal hub" and host.caption(body) == "")
    check_replacement(enable, disable)
    assert(host.can_operate_locks())
    host.tick(500)
    assert(host.caption(body) == "Hub connection established. Incoming and outgoing links are active.")
    reload("original")
    dialog(true)
  end
  return nil
end

local function try_inactive(first, second)
  for _, button in ipairs({first, second}) do
    assert(host.bounds(button, "w") > 0)
    host.mouse(button, true)
    host.mouse(button, false)
    assert(not host.modal())
  end
end

local function retained()
  assert(host.lan_node() == 29)
  dialog(false)
  reload("access")
  assert(host.caption(subtitle) == "Internal hub")
  controls(true, false)
  check_replacement(enable, disable)
  assert(not host.can_operate_locks())
  try_inactive(custom_enable, custom_disable)
  reload("original")
  dialog(false)
  return nil
end

local function bridge_message()
  assert(host.caption(subtitle) == "Isolation Bridge" and host.caption(body) == "Isolation bridge accessed.")
  assert(host.bounds(bridge_enable, "w") > 0 and host.bounds(bridge_disable, "w") > 0)
  assert(not host.can_operate_locks() and not host.permits("files.list"))
end

local function bridge(development)
  bridge_message()
  if development then
    local title = "messagescreen_maintitle"
    local company = host.caption(title)
    local custom = "This security lock is open. Systems on either side can communicate."
    host.tick(200)
    reload("access")
    assert(host.caption(title) == company and host.bounds(title, "x") == 72)
    assert(host.caption(subtitle) == "Internal hub")
    local partial = host.caption(body)
    assert(#partial > 0 and #partial < #custom and string.sub(custom, 1, #partial) == partial)
    reload("bad-access")
    assert(host.caption(body) == partial and host.bounds(body, "x") == 72)
    host.tick(200)
    assert(host.caption(body) == custom)
    reload("original")
    bridge_message()
  end
  return nil
end

local function retained_bridge()
  bridge_message()
  local node = host.lan_node()
  reload("access")
  assert(host.caption(subtitle) == "Internal hub" and host.lan_node() == node)
  check_replacement(bridge_enable, bridge_disable)
  try_inactive(custom_enable, custom_disable)
  reload("original")
  bridge_message()
  return nil
end

local function bad_confirmation()
  reload("bad-confirmation")
  local path, node = host.lan_path(), host.lan_node()
  host.mouse(custom_enable, true)
  host.mouse(custom_enable, false)
  assert(host.modal() and host.caption("msgbox_title") == "Action failed")
  assert(host.contains(host.diagnostic(), "cannot read undeclared catalog namespace"))
  assert(host.lan_node() == node and host.lan_path() == path)
  host.dismiss()
  return nil
end

local function bridge_captions()
  local lock = "lansystem " .. host.shared_lock()
  local path, node = host.lan_path(), host.lan_node()
  local identity, x, width = host.control(lock), host.bounds(lock, "x"), host.bounds(lock, "w")
  assert(host.caption(lock) == "Locks A and B" and width > 0)
  reload_layout("bridge-captions")
  assert(not host.modal() and host.caption(lock) == "Lock", host.diagnostic())
  host.discovery(1)
  assert(host.caption(lock) == "Locks A and B" and visible(lock))
  host.discovery(0)
  assert(host.caption(lock) == "" and not visible(lock))
  host.discovery(2)
  assert(host.caption(lock) == "Lock" and host.control(lock) == identity)
  reload_layout("bad-bridge-captions")
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid LAN node caption case"))
  assert(host.caption(lock) == "Lock" and host.control(lock) == identity)
  host.dismiss()
  reload_layout("original")
  assert(not host.modal() and host.caption(lock) == "Locks A and B")
  assert(host.control(lock) == identity and host.bounds(lock, "x") == x and host.bounds(lock, "w") == width)
  assert(host.lan_path() == path and host.lan_node() == node)
  return nil
end

local function apply_bridge(id)
  reload("access")
  assert(host.bounds(id, "w") > 0)
  host.key("Return", false)
  assert(not host.modal())
  host.mouse(id, true)
  host.mouse(id, false)
  assert(host.modal() and host.caption("msgbox_title") == "LAN locks")
  host.manifest("original")
  return nil
end

return {
  bad_confirmation = bad_confirmation,
  bridge_captions = bridge_captions,
  enable_bridge = function() return apply_bridge(custom_enable) end,
  disable_bridge = function() return apply_bridge(custom_disable) end,
  welcome = welcome, authenticate_with_extra_control = authenticate_with_extra_control,
  granted = granted, retained = retained, returned = returned,
  bridge = bridge, retained_bridge = retained_bridge,
}
