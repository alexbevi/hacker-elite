-- SPDX-License-Identifier: GPL-3.0-or-later

local function reload()
  local suffix = " " .. host.instance()
  local title = "decrypter_title" .. suffix
  local progress = "decrypter_progress" .. suffix
  host.advance(100)
  host.advance(100)
  local work = host.completed()
  assert(work > 0 and host.caption(progress) == "Decrypting...")
  local previous = host.control(progress)
  host.set_speed(0)
  host.move(title)
  local x, y = host.bounds(title, "x"), host.bounds(title, "y")
  host.key("F5", false)
  assert(host.diagnostic() == "" and host.control(progress) ~= previous)
  assert(host.completed() == work)
  assert(host.bounds(title, "x") == x and host.bounds(title, "y") == y)
  assert(host.bounds(progress, "w") == host.progress_width(150))
  assert(host.tooltip(progress) == "Work indicator")
  assert(host.caption(progress) == "Decrypting...")
  assert(host.rgb(x + 4, y + 4) == 0x395ba7)
  host.set_speed(1)
  return nil
end

return {reload = reload}
