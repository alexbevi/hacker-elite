-- SPDX-License-Identifier: GPL-3.0-or-later

local title = "memory_title"

local function row_pixel()
  local row = "memory_block " .. host.slot()
  return host.rgb(host.bounds(row, "x") + 41, host.bounds(row, "y") + 3)
end

local function delivery(mode)
  host.mouse("hud_memory", false)
  local memory, empty = host.control(title), row_pixel()
  local disconnect = mode == "disconnect"
  local deferred = mode == "deferred"
  host.queue_delivery(deferred and 1 or 2)

  if not deferred then
    host.tick(1)
    local diagnostic = host.diagnostic()
    assert(diagnostic ~= "" and host.modal(), "Invalid program preview was accepted")
    assert(host.same_world() and host.same_save() and host.connected() == disconnect)
    assert(host.control(title) == memory and not host.exists("disconnectedscreen_loginslost"))
    assert(host.silent(), "Rejected delivery published audio")
    host.dismiss()
    host.repair_delivery()
  end

  host.preview_delivery()
  host.tick(1)
  local diagnostic = host.diagnostic()
  assert(diagnostic == "" and not host.modal(), diagnostic)
  assert(host.published_preview() and host.installed() and host.same_save(), "Delivery did not publish the prepared world")
  assert(not host.connected() and host.exists("disconnectedscreen_click 0 127.0.0.1") == disconnect)
  assert(host.control(title) == memory and host.exists(host.delivery_badge()))

  if deferred then
    assert(row_pixel() == empty, "Deferred delivery refreshed the pane during publication")
    host.mouse("hud_memory", false)
    host.mouse("hud_memory", false)
  end
  assert(row_pixel() ~= empty, "Memory did not display the installed program")
  return nil
end

return {
  disconnect = function() return delivery("disconnect") end,
  refresh = function() return delivery("refresh") end,
  deferred = function() return delivery("deferred") end,
}
