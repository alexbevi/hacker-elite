-- SPDX-License-Identifier: GPL-3.0-or-later

local function finish_download()
  for _ = 1, 100 do
    if host.phase() ~= "downloading" then break end
    host.tick()
  end
  assert(host.phase() == "destination", "Visible work did not finish the download")
end

local function lifecycle(required)
  local original = host.world()
  host.launch()
  host.bind_source()
  assert(host.world() == original, "Binding changed the saved world or RNG")
  assert(host.phase() == "source" and host.required() == required)
  assert(host.last_target() and host.target_x() == 15)

  host.tick()
  assert(host.phase() == "downloading" and host.completed() == 0, "The first tick consumed work")
  host.visible(false)
  host.tick()
  assert(host.phase() == "downloading" and host.completed() == 0, "Hidden work advanced the copy")

  host.visible(true)
  host.connect("128.185.0.8")
  host.tick()
  assert(host.completed() > 0, "Copying stopped after changing the active connection")
  host.connect("128.185.0.4")
  host.authenticate_source()
  local before_download = host.world()
  finish_download()
  assert(host.completed() == required and host.selected() and host.pickup())

  assert(host.target_remote(0) == "handled", "An occupied slot was not handled without writing")
  assert(host.phase() == "destination" and host.last_target())
  assert(host.world() == before_download, "Work or an occupied slot changed the saved world or RNG")
  host.tick()
  host.erase_source()
  host.tick()
  assert(host.phase() == "destination", "The ready tick looked up the missing source prematurely")
  assert(host.target_remote(0) == "handled")
  assert(host.phase() == "absent" and host.retired(), "A target attempt retained a copy with no source")

  host.restore_source()
  host.launch()
  host.bind_source()
  host.tick()
  finish_download()
  assert(host.prepare_gateway_target(), "The automatic destination did not prepare storage")
  local proposed = host.prepared_gateway_bank()
  host.disconnect()
  host.commit_gateway_target()
  assert(host.gateway_bank() == proposed, "The checked copy did not publish the prepared bank")
  assert(host.phase() == "stored" and host.last_target())
  assert(host.matches_source(0), "First-fit storage lost file metadata or changed its destination")

  host.tick()
  assert(host.phase() == "source" and host.completed() == 0 and host.required() == 0 and host.selected(),
    "The next visible tick did not reset and reselect the stored copy")

  local bank = host.gateway_bank()
  host.save_and_restore()
  assert(host.gateway_bank() == bank and host.tasks_empty(),
    "Save and reload lost the bank or revived a transient task")
  return nil
end

local function no_reselection()
  host.launch()
  host.bind_source()
  local world = host.world()
  host.tick()
  finish_download()
  assert(host.last_target() and not host.selected() and not host.pickup() and host.world() == world,
    "The replacement changed work or selected the ready copier")

  host.select_task()
  assert(host.prepare_gateway_target())
  local proposed = host.prepared_gateway_bank()
  host.commit_gateway_target()
  host.tick()
  assert(host.phase() == "source" and host.required() == 0 and host.completed() == 0 and not host.selected(),
    "The replacement picked up the reset copier")
  assert(host.gateway_bank() == proposed, "The replacement interfered with the manual store")
  return nil
end

local function hidden_disconnect()
  host.launch()
  host.bind_source()
  host.tick()
  host.visible(false)
  host.disconnect()
  host.tick()
  assert(host.phase() == "downloading", "A hidden copy retired on disconnect")
  host.visible(true)
  host.tick()
  assert(host.phase() == "absent", "A visible copy survived disconnect")
  return nil
end

return {
  bundled = function() return lifecycle(270) end,
  replacement = function() return lifecycle(135) end,
  no_reselection = no_reselection,
  hidden_disconnect = hidden_disconnect,
}
