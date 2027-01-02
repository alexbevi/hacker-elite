-- SPDX-License-Identifier: GPL-3.0-or-later

local function play()
  local suffix = " " .. host.instance()
  local title = "proxydisable_title" .. suffix
  local border = "proxydisable_border" .. suffix
  local bar = "proxydisable_progress" .. suffix
  local close = "proxydisable_close" .. suffix
  local dismiss = "proxydisable_dismiss" .. suffix
  local work = host.progress()
  local width = host.bounds(bar, "w")
  local cpu = host.control("svb_priority 0")
  local old_close = host.control(close)
  assert(work ~= "" and width > 0 and host.bounds(title, "x") == 265)
  local bar_x, bar_y = host.bounds(bar, "x"), host.bounds(bar, "y")
  local function fill_rgb(dx)
    return host.rgb(bar_x + dx, bar_y + 2)
  end
  local default = fill_rgb(0)
  assert((default >> 8 & 255) > (default & 255), "Default fill lost its early green")

  host.point_at(title)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.progress() == work and host.bounds(bar, "w") == width)
  assert(host.control("svb_priority 0") == cpu and host.bounds(title, "x") == 254)
  assert(host.caption(bar) == "Reloaded work" and host.exists(dismiss) and not host.exists(close))
  assert(fill_rgb(0) == 0xff00ff)
  host.interact("hover", bar)
  assert(fill_rgb(0) == 0x00ff00)
  host.interact("hover", border)
  assert(host.rgb(host.bounds(border, "x") + 4, host.bounds(border, "y")) == 0xffff00)
  host.interact("reset", border)
  host.activate_retired(old_close)
  host.tick(1)
  assert(host.progress() == work, "The retired Close callback reached the task")

  local accepted = host.control(dismiss)
  local function reject(manifest, diagnostic)
    host.select_manifest("software-progress-reload", manifest)
    host.point_at(title)
    host.key("F5", false)
    assert(host.modal() and host.contains(host.diagnostic(), diagnostic))
    assert(host.control(dismiss) == accepted and host.caption(bar) == "Reloaded work")
    assert(host.progress() == work and host.bounds(bar, "w") == width)
    assert(host.control("svb_priority 0") == cpu)
    host.dismiss()
    assert(fill_rgb(0) == 0xff00ff)
  end

  reject("bad", "fixture progress layout rejection")
  reject("invalid-update", "handle")
  reject("invalid-effects", "Progress panel effect is unavailable on this presenter")
  reject("missing-update-route", "Unavailable progress panel update view")
  reject("missing-caption", "Missing progress tool caption 'updated'")
  reject("invalid-palette", "Progress fills must use consecutive widths")
  reject("invalid-layers", "Unknown or repeated progress panel draw order entry")
  reject("invalid-caption-placement", "Progress caption clip exceeds its panel")
  reject("invalid-input", "Unavailable progress panel command")
  reject("mixed-work", "Progress panel inputs must use the same work command")
  reject("invalid-dispatch", "Unavailable or duplicate progress panel dispatch command")
  reject("bad-program", "Invalid progress panel program key")
  reject("invalid-frame", "Invalid progress panel frame service")
  reject("invalid-preparation", "Invalid progress panel input preparation phase")

  local function reload(manifest)
    host.select_manifest("software-progress-reload", manifest)
    host.point_at(title)
    host.key("F5", false)
    assert(not host.modal() and host.diagnostic() == "")
  end

  reload("progress-under-border")
  assert(host.progress() == work and host.bounds(bar, "w") == width)
  assert(fill_rgb(0) ~= 0xff00ff, "The selected border layer did not cover the fill")
  reload("moved")
  assert(fill_rgb(0) == 0xff00ff and host.control("svb_priority 0") == cpu)

  local function caption_ink(offset, width)
    return host.ink(bar_x + offset, bar_y, width, 13, 170)
  end
  assert(caption_ink(5, 24) > 0, "The default caption did not draw at its reference inset")
  reload("caption-placement")
  assert(host.progress() == work and host.caption(bar) == "Reloaded work")
  assert(caption_ink(5, 24) == 0 and caption_ink(30, 5) > 0 and caption_ink(35, 60) == 0,
    "Reload did not apply the selected caption origin and clip")
  reload("moved")

  reload("select-on-primary")
  host.deselect()
  assert(not host.selected())
  host.mouse(title, false)
  host.tick(1)
  assert(host.selected() and host.progress() == work, "Lua did not remap the primary control to selection")

  reload("ignore-close")
  host.mouse(dismiss, false)
  host.tick(1)
  assert(host.progress() == work and host.exists(dismiss), "Unbound input dismissed the task")
  reload("alternate-program")
  assert(host.progress() == work and host.bounds(bar, "w") == width)
  assert(host.control("svb_priority 0") == cpu and host.bounds(title, "x") == 242)

  host.resume()
  for _ = 1, 12 do
    if host.progress() ~= work then break end
    host.tick(100)
  end
  assert(host.progress() ~= work and host.progress() ~= "", "Work did not continue after reload")
  assert(host.bounds(bar, "w") == 103 and host.caption(bar) == "Named progress",
    "The new program key did not select the alternate progress policy")

  reload("negative-update")
  assert(host.bounds(bar, "w") == 103 and host.bounds(title, "x") == 242)
  for _ = 1, 12 do
    if host.bounds(bar, "w") == -24 then break end
    host.tick(100)
  end
  assert(host.bounds(bar, "w") == -24 and fill_rgb(-7) == 0x00ffff)
  assert(fill_rgb(-25) ~= 0x00ffff and fill_rgb(0) ~= 0x00ffff, "Negative fill drew outside its span")

  reload("caption-only")
  local before_caption_only = host.progress()
  for _ = 1, 12 do
    if host.progress() ~= before_caption_only then break end
    host.tick(100)
  end
  assert(host.progress() ~= before_caption_only and host.progress() ~= "", "Caption-only update stopped work")
  assert(host.bounds(bar, "w") == -24 and host.caption(bar) == "Reloaded work",
    "Caption-only update changed the retained width or skipped its caption")

  host.mouse(dismiss, false)
  host.tick(1)
  assert(host.progress() == "" and not host.exists(dismiss) and not host.exists("svb_priority 0"))
  return nil
end

return {play = play}
