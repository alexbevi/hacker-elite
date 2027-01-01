-- SPDX-License-Identifier: GPL-3.0-or-later

local function click(id)
  host.release_at(host.bounds(id, "x") + 1, host.bounds(id, "y") + 1)
end

local function text(id, value)
  click(id)
  host.key("Escape", false)
  host.text_input(value)
end

local function connect(address)
  local index = host.link(address)
  assert(index >= 0, "Missing service link " .. address)
  click("linksscreen_link " .. index)
  for _ = 1, 18 do
    if not host.exists("dialler.number") then break end
    host.advance(110)
  end
end

local function disconnect()
  click("worldmap_connect")
  click("disconnectedscreen_click 0 127.0.0.1")
  host.advance(1100)
end

local function hide(task)
  -- Simulate RemoveInterface by removing registrations without stopping the task.
  for _, part in ipairs({"title", "border", "progress", "close"}) do
    host.release("decypher_" .. part .. " " .. task)
  end
  host.advance(0)
end

local function buy()
  connect("128.185.0.8")
  click("useridscreen_code 0")
  host.advance(5000)
  click("useridscreen_proceed")
  host.advance(1500)
  assert(host.market_access(), "Market login was denied")
  click("menuscreentext 2 6 128.185.0.8")
  host.advance(1100)
  local sale = host.find_control("SWsale ", "Decypher")
  assert(sale ~= "", "Market lost Decypher")
  local balance = host.balance()
  click(sale)
  click("swsales_accept")
  host.advance(1100)
  assert(host.balance() == balance - 3000 and host.has_program("Decypher", 1.0),
    "Actual market did not purchase Decypher v1")
  disconnect()
end

local function launch()
  click("hud_software")
  host.advance(600)
  click("hud_swmenu 4")
  host.advance(500)
  local program = host.find_control("hud_software ", "Decypher")
  assert(program ~= "", "Purchased Decypher is absent from launcher")
  click(program)
  local task = host.instance()
  assert(task > 0, "Desktop did not launch Decypher")
  return task
end

local function resume_from_cpu(task, progress)
  local work, cells, seed = host.work(), host.unlocked(), host.random_seed()
  local old = host.control(progress)
  hide(task)
  host.advance(300)
  assert(host.instance() == task and host.work() == work and host.unlocked() == cells and host.random_seed() == seed
    and not host.exists(progress), "Hidden controls advanced work, cells or RNG")

  click("svb_priority 0")
  local shown = host.control(progress)
  assert(shown ~= old and host.caption(progress) == "Select target" and host.bounds(progress, "w") == 120
    and host.bounds(progress, "x") == 285 and host.bounds(progress, "y") == 450
    and host.instance() == task and host.work() == work and host.unlocked() == cells,
    "CPU recreation lost controls or retained work")
  click("svb_priority 0")
  assert(host.control(progress) == shown, "CPU click recreated a visible window")
  local completed = host.completed()
  host.advance(100)
  assert(host.completed() > completed and host.caption(progress) == "Select target",
    "Recreated window restarted work or changed the caption")
  hide(task)
end

local function return_to_site(task, progress, site)
  local work = host.work()
  disconnect()
  connect(site)
  assert(host.instance() == task and host.work() == work and not host.exists(progress),
    "Normal connection revealed or retired hidden work")
  click("messagescreen_click 1 " .. site)
  assert(host.exists(progress) and host.instance() == task, "Page transition did not reveal work before dispatch")
  host.advance(100)
  assert(host.instance() == 0 and not host.exists(progress), "Revealed work survived a non-cypher page")
end

local function return_to_challenge(task, progress)
  local work, completed, grid = host.work(), host.completed(), host.grid()
  click("cypherscreen_proceed")
  assert(host.exists(progress), "Child return failed to show task")
  click("highsecurity_systemtitle 1")
  assert(not host.grid_active(grid) and host.unlocked() == 420 and host.instance() == task and host.work() == work,
    "Same-ID return retained cells or restarted work")
  host.advance(100)
  assert(host.unlocked() == 0 and host.completed() > completed, "Retained work missed the new grid")
  for _ = 1, 30 do
    if host.finished() then break end
    host.advance(100)
  end
  assert(host.finished(), "Replacement work failed to finish")

  hide(task)
  host.advance(300)
  assert(host.instance() == task, "Hidden finished task retired")
  click("svb_priority 0")
  assert(host.instance() == task and host.exists(progress), "CPU recreation retired finished work before dispatch")
  host.advance(100)
  assert(host.instance() == 0 and not host.exists(progress), "Visible finished tick retained task or controls")
  click("cypherscreen_proceed")
  click("highsecurity_proceed")
  assert(host.principal_security() == 4 and host.high_security_hacks() == 1,
    "Hidden and revealed entry lost final authority")
end

local function run(replacement)
  click("okbutton 0 0 127.0.0.1")
  host.advance(1100)
  buy()
  local site = host.challenge_site()
  connect(site)
  click("messagescreen_click 1 " .. site)
  click("highsecurity_systemtitle 0")
  text("useridscreen_name", "readonly")
  text("useridscreen_code", "ro")
  click("useridscreen_proceed")
  click("highsecurity_systemtitle 1")

  local task = launch()
  local progress = "decypher_progress " .. task
  click("cypherscreen_cypher")
  host.advance(100)
  resume_from_cpu(task, progress)
  if replacement then
    return_to_challenge(task, progress)
  else
    return_to_site(task, progress, site)
  end
  local diagnostic = host.diagnostic()
  assert(diagnostic == "" and not host.modal(), diagnostic)
  return nil
end

return {
  bundled = function() return run(false) end,
  replacement = function() return run(true) end,
}
