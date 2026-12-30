-- SPDX-License-Identifier: GPL-3.0-or-later

local function open()
  assert(not host.hit_region)
  host.pointer_events()
  return "visible"
end

local function expected_region(screen, x, y)
  if screen == "replacement" then
    assert(x == 8 and y == 9)
    return "new.plot"
  end
  if screen == "clear" then
    assert(x == 8 and y == 9)
    return ""
  end
  if x == 0 and y == 0 then return "origin" end
  if x == 12 and y == 9 then return "plot" end
  if x == 20 and y == 9 then return "" end
  assert((x == 8 and y == 9) or (x == 9 and y == 10))
  return "plot.overlay"
end

local function handle(screen, event, key, x, y)
  assert(not host.region)
  local hit = host.hit_region()
  if event == "press" or event == "move" or event == "click" then
    assert(hit == expected_region(screen, x, y))
    if screen == "deferred" and event == "click" then
      host.command("plant", "bean")
      return "replacement"
    end
  else
    assert(hit == "")
    if event == "quit" then
      host.close()
    elseif event == "key" then
      if key == "C" then
        assert(screen == "replacement")
        return "clear"
      end
      assert(key == "Space" and screen == "visible")
      host.defer_frame()
      return "deferred"
    else
      assert(event == "cancel")
    end
  end
  host.defer_frame()
  return screen
end

local function compose(screen)
  assert(not host.hit_region)
  if screen == "clear" then
    host.rect(4, 6, 16, 12, 0x443322)
  elseif screen == "replacement" then
    host.rect(4, 6, 16, 12, 0x654321)
    host.rect(8, 14, 3, 1, 0x10DD55)
    host.region("new.plot", 8, 9, 4, 4)
  else
    assert(screen == "visible")
    host.rect(4, 6, 16, 12, 0x654321)
    host.region("origin", 0, 0, 1, 1)
    host.region("plot", 4, 6, 16, 12)
    host.region("plot.overlay", 8, 9, 4, 4)
  end
  return nil
end

return {open = open, handle = handle, compose = compose}
