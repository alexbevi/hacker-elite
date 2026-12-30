-- SPDX-License-Identifier: GPL-3.0-or-later

local function play()
  local suffix = " " .. host.instance()
  local title = "proxydisable_title" .. suffix
  local bar = "proxydisable_progress" .. suffix
  local close = "proxydisable_close" .. suffix
  local dismiss = "proxydisable_dismiss" .. suffix
  local work = host.progress()
  local width = host.bounds(bar, "w")
  local cpu = host.control("svb_priority 0")
  local old_close = host.control(close)
  assert(work ~= "" and width > 0 and host.bounds(title, "x") == 265)

  host.point_at(title)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.progress() == work and host.bounds(bar, "w") == width)
  assert(host.control("svb_priority 0") == cpu and host.bounds(title, "x") == 254)
  assert(host.caption(bar) == "Reloaded work" and host.exists(dismiss) and not host.exists(close))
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
  end

  reject("bad", "fixture progress layout rejection")
  reject("invalid-update", "handle")
  reject("missing-update-route", "Unavailable progress panel update view")
  reject("missing-caption", "Missing progress tool caption 'updated'")

  host.resume()
  for _ = 1, 12 do
    if host.progress() ~= work then break end
    host.tick(100)
  end
  assert(host.progress() ~= work and host.progress() ~= "", "Work did not continue after reload")
  assert(host.bounds(bar, "w") == 111 and host.caption(bar) == "Named progress",
    "The next update used the old panel policy")
  host.mouse(dismiss, false)
  host.tick(1)
  assert(host.progress() == "" and not host.exists(dismiss) and not host.exists("svb_priority 0"))
  return nil
end

return {play = play}
