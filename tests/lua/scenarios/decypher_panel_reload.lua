-- SPDX-License-Identifier: GPL-3.0-or-later

local function moving()
  local suffix = " " .. host.instance()
  local title = "decypher_title" .. suffix
  local progress = "decypher_progress" .. suffix
  local close = "decypher_close" .. suffix
  local dismiss = "decypher_dismiss" .. suffix
  host.point_at(title)
  local x, y = host.bounds(title, "x"), host.bounds(title, "y")
  local progress_x = host.bounds(progress, "x")
  local width = host.bounds(progress, "w")
  local cpu = host.control("svb_priority 0")
  local retired = host.control(close)

  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.same_work() and host.control("svb_priority 0") == cpu)
  assert(host.bounds(title, "x") == x and host.bounds(title, "y") == y)
  assert(host.bounds(progress, "x") == progress_x + 12 and host.bounds(progress, "w") == width)
  assert(not host.exists(close) and host.exists(dismiss))
  host.activate_retired(retired)
  assert(host.same_work(), "Retired Decypher Close reached the running task")
  return nil
end

local function rejected()
  local suffix = " " .. host.instance()
  local title = "decypher_title" .. suffix
  local progress = "decypher_progress" .. suffix
  local dismiss = "decypher_dismiss" .. suffix
  local accepted = host.control(dismiss)
  local cpu = host.control("svb_priority 0")
  local caption = host.caption(progress)
  local width = host.bounds(progress, "w")

  host.select_manifest("decypher-panel-reload", "bad")
  host.point_at(title)
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "fixture Decypher panel rejection"))
  assert(host.same_work() and host.control(dismiss) == accepted and host.control("svb_priority 0") == cpu)
  assert(host.caption(progress) == caption and host.bounds(progress, "w") == width)
  host.dismiss()
  return nil
end

return {moving = moving, rejected = rejected}
