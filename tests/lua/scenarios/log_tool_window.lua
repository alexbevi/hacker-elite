-- SPDX-License-Identifier: GPL-3.0-or-later

local function check_palette(border)
  local x = host.bounds(border, "x") + host.bounds(border, "w") - 3
  local y = host.bounds(border, "y")
  for index, state in ipairs({"reset", "hover", "press"}) do
    host.interact(state, border)
    local pixel = host.rgb(x, y + 5)
    local channels = {pixel >> 16, (pixel >> 8) & 255, pixel & 255}
    for other, value in ipairs(channels) do
      if other ~= index then
        assert(channels[index] > value + 40, "Replacement border color did not render in " .. state)
      end
    end
    if index > 1 then
      assert(host.rgb(x, y) == 0xff00ff, "Replacement outline did not render in " .. state)
    end
  end
  host.interact("reset", border)
end

local function reload()
  local prefix = host.prefix()
  local suffix = " " .. host.instance()
  local title, progress = prefix .. "title" .. suffix, prefix .. "progress" .. suffix
  host.set_speed(0)
  host.move(title)
  local x, y = host.bounds(title, "x"), host.bounds(title, "y")
  local target = "logscreen_log 0"
  local target_x, target_y = host.bounds(target, "x"), host.bounds(target, "y")
  local previous, work, caption = host.control(progress), host.completed(), host.caption(progress)
  assert(caption ~= "Select target log")
  assert(host.tooltip(title) == "Log Deleter v1.0", "Default title did not format the installed version")

  host.key("F5", false)
  assert(host.diagnostic() == "" and host.control(progress) ~= previous)
  assert(host.completed() == work, "Reload changed the accepted work count")
  assert(host.caption(progress) == caption, "Reload changed the current caption")
  assert(host.bounds(title, "x") == x and host.bounds(title, "y") == y)
  assert(host.bounds(progress, "w") == host.progress_width(150))
  assert(host.tooltip(title) == "Tool panel v1.0")
  assert(host.rgb(x + 4, y + 4) == 0x6267b5)
  check_palette(prefix .. "border" .. suffix)
  local fill_x = host.bounds(progress, "x") + 2
  local fill_y = host.bounds(progress, "y") + 2
  assert(host.bounds(progress, "w") > 3)
  assert(host.rgb(fill_x, fill_y) == 0xff0000, "Replacement progress fill did not render")
  host.interact("hover", progress)
  assert(host.rgb(fill_x, fill_y) == 0x00ff00, "Replacement hovered progress fill did not render")
  host.interact("reset", progress)
  host.tick(250)
  assert(host.bounds(title, "y") ~= target_y, "Reload shortened the active movement")
  host.tick(750)
  assert(host.bounds(title, "x") == target_x and host.bounds(title, "y") == target_y)
  assert(host.completed() == work)
  host.set_speed(1)
  return nil
end

local function retarget()
  local prefix = host.prefix()
  local suffix = " " .. host.instance()
  local title, progress = prefix .. "title" .. suffix, prefix .. "progress" .. suffix
  local target = "logscreen_log 1"
  local target_x, target_y = host.bounds(target, "x"), host.bounds(target, "y")
  host.mouse(progress, true)
  host.mouse(progress, false)
  host.tick(1)
  host.move_at(500, 400)
  host.tick(1)
  host.mouse(target, true)
  host.mouse(target, false)
  host.tick(100)
  assert(host.completed() > 0, "Work waited for the replacement movement")
  assert(host.progress_width(150) < 150 and host.bounds(progress, "w") == 150,
         "Replacement view did not retain the previous width during partial work")
  assert(host.bounds(title, "y") ~= target_y, "Movement finished before its declared duration")
  host.set_speed(0)
  local work = host.completed()
  host.tick(110)
  assert(host.bounds(title, "x") == target_x and host.bounds(title, "y") == target_y,
         "The next movement did not use the replacement duration")
  local border = prefix .. "border" .. suffix
  assert(host.bounds(border, "x") == target_x + 16 and host.bounds(border, "y") == target_y + 3,
         "The next movement did not use the replacement default border offset")
  assert(host.bounds(progress, "x") == target_x + 20 and host.bounds(progress, "y") == target_y + 1,
         "The default displaced the explicit progress offset")
  assert(host.completed() == work)
  return nil
end

return {reload = reload, retarget = retarget}
