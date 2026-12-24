-- SPDX-License-Identifier: GPL-3.0-or-later
local subtitle, body = "messagescreen_subtitle", "messagescreen_message"
local ok, enable, disable = "lan_authentication_ok", "lan_enable_locks", "lan_disable_locks"
local bridge_enable, bridge_disable = "lan_enable_bridge", "lan_disable_bridge"
local welcome_text = "This server controls access to linked parts of the LAN. Verify your credentials to operate its locks."
local grant_text = "You have access to the locks assigned to this server."

local function controls(dialog, authorized)
  assert((host.bounds(ok, "w") > 0) == not dialog)
  assert((host.bounds(enable, "w") > 0) == dialog)
  assert((host.bounds(disable, "w") > 0) == dialog)
  assert(host.can_operate_locks() == authorized and not host.permits("files.list"))
end

local function reload(name)
  local path = host.lan_path()
  host.manifest(name)
  host.key("F5", false)
  assert(host.lan_path() == path)
  if name == "bad-access" then
    assert(host.modal() and host.contains(host.diagnostic(), "Expected a static label"))
    host.dismiss()
  else
    assert(not host.modal(), host.diagnostic())
    assert(host.bounds(body, "x") == (name == "original" and 54 or 72))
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

local function dialog(authorized)
  assert(host.caption(subtitle) == "LAN lock controls" and host.caption(body) == grant_text)
  controls(true, authorized)
end

local function granted(development)
  dialog(true)
  if development then
    reload("access")
    assert(host.caption(subtitle) == "Internal hub" and host.caption(body) == "")
    controls(true, true)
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
  reload("bad-access")
  controls(true, false)
  try_inactive(enable, disable)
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
  try_inactive(bridge_enable, bridge_disable)
  reload("original")
  bridge_message()
  return nil
end

return {
  welcome = welcome, granted = granted, retained = retained, returned = returned,
  bridge = bridge, retained_bridge = retained_bridge,
}
