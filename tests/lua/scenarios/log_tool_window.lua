-- SPDX-License-Identifier: GPL-3.0-or-later

local function reload()
  local prefix = host.prefix()
  local suffix = " " .. host.instance()
  local title, progress = prefix .. "title" .. suffix, prefix .. "progress" .. suffix
  host.set_speed(0)
  host.move(title)
  local x, y = host.bounds(title, "x"), host.bounds(title, "y")
  local previous, work, caption = host.control(progress), host.completed(), host.caption(progress)
  assert(caption ~= "Select target log")

  host.key("F5", false)
  assert(host.diagnostic() == "" and host.control(progress) ~= previous)
  assert(host.completed() == work, "Reload changed the accepted work count")
  assert(host.caption(progress) == caption, "Reload changed the current caption")
  assert(host.bounds(title, "x") == x and host.bounds(title, "y") == y)
  assert(host.bounds(progress, "w") == host.progress_width(150))
  assert(host.tooltip(title) == "Tool panel v1.0")
  assert(host.rgb(x + 4, y + 4) == 0x6267b5)
  host.set_speed(1)
  return nil
end

return {reload = reload}
