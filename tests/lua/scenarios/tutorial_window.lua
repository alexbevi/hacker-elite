-- SPDX-License-Identifier: GPL-3.0-or-later

local function replacement()
  local suffix = " " .. host.instance()
  local title = "tutorial_title" .. suffix
  local body = "tutorial_text" .. suffix
  local next_button = "tutorial_next" .. suffix
  local close = "tutorial_close" .. suffix

  assert(host.bounds(title, "x") == 260 and host.bounds(title, "y") == 390)
  assert(host.caption(title) == "Guided Tour")
  assert(host.bounds(body, "x") == 260 and host.bounds(body, "y") == 403)
  assert(host.bounds(close, "x") == 535 and host.bounds(next_button, "x") == 507)
  local prompt = host.prompt()
  host.advance(400)
  assert(host.caption(body) ~= prompt)
  host.advance(200)
  assert(host.caption(body) == prompt)
  host.mouse(next_button, false)
  host.advance(100)
  assert(host.lesson() == "hacker-elite:tutorial.desktop.move")
  host.mouse(close, false)
  host.advance(1)
  assert(not host.exists(title) and not host.exists(body))
  return nil
end

local function frame_failure()
  local suffix = " " .. host.instance()
  local title = "tutorial_title" .. suffix
  assert(host.exists(title) and host.exists("svb_priority_mask 0"))
  host.advance(3000)
  host.activate("tutorial_next" .. suffix)
  host.advance(100)

  local diagnostic = host.diagnostic()
  assert(host.contains(diagnostic, "Rejected tutorial frame"),
         "The next lesson did not report its frame failure: " .. diagnostic)
  assert(not host.exists(title) and not host.exists("tutorial_text" .. suffix))
  assert(not host.exists("svb_priority_mask 0"), "The failed view left a CPU row")
  host.advance(1)
  assert(host.modal(), "The next frame did not show the task failure notice")
  host.dismiss()
  host.advance(100)
  assert(not host.modal() and host.diagnostic() == "", "The retired view ran again")
  return nil
end

local function open_status_in_hardware_lesson()
  local suffix = " " .. host.instance()
  local next_button = "tutorial_next" .. suffix
  host.advance(3000)
  host.mouse(next_button, false)
  host.advance(100)
  host.mouse(next_button, false)
  host.advance(100)
  assert(host.lesson() == "hacker-elite:tutorial.desktop.hardware.open")

  host.mouse("hud_status", false)
  host.advance(100)
  assert(host.exists("status_title"))
  return suffix
end

local function classified()
  local suffix = open_status_in_hardware_lesson()
  assert(host.lesson() == "hacker-elite:tutorial.desktop.hardware.gateway")
  host.mouse("tutorial_close" .. suffix, false)
  host.advance(1)
  return nil
end

local function invalid_classification()
  local suffix = open_status_in_hardware_lesson()
  assert(host.lesson() == "hacker-elite:tutorial.desktop.hardware.open")
  local diagnostic = host.diagnostic()
  assert(host.contains(diagnostic, "Invalid tutorial pane classification"), diagnostic)
  host.advance(100)
  assert(host.diagnostic() == "")
  host.mouse("tutorial_close" .. suffix, false)
  host.advance(1)
  return nil
end

local function click(id)
  host.mouse(id, true)
  host.mouse(id, false)
end

local function remote_classification(replacement_selected)
  local suffix = " " .. host.instance()
  local next_button = "tutorial_next" .. suffix
  local function expect(lesson)
    local actual = host.lesson()
    assert(actual == "hacker-elite:tutorial.hack." .. lesson, "Expected " .. lesson .. ", got " .. actual)
  end
  click("okbutton 0 0 127.0.0.1")
  host.advance(3000)
  expect("welcome")
  click(next_button)
  host.advance(100)
  expect("mission.open")
  click("hud_mission 0")
  host.advance(100)
  expect("mission.aim")
  click("mission_close")
  host.advance(100)
  click(next_button)
  host.advance(100)
  -- The disconnected branch advances through a step without a new caption.
  host.advance(100)
  expect("connection.test")

  click("linksscreen_link 0")
  local welcome = "messagescreen_click 1 128.185.0.4"
  for _ = 1, 100 do
    host.advance(100)
    if host.exists(welcome) and not host.exists("dialler.number") then break end
  end
  assert(host.exists(welcome), host.diagnostic())
  expect("connection.verify")

  click(next_button)
  host.advance(100)
  -- Give the next task tick an opportunity to consume the published page.
  host.advance(100)
  if not replacement_selected then
    expect("connection.opening")
    click(welcome)
    host.advance(100)
    assert(host.exists("useridscreen_image"))
  else
    assert(host.exists(welcome) and not host.exists("useridscreen_image"))
  end
  expect("authentication.user-id")
  click("tutorial_close" .. suffix)
  host.advance(1)
  return nil
end

return {
  replacement = replacement,
  frame_failure = frame_failure,
  classified = classified,
  invalid_classification = invalid_classification,
  default_remote = function() return remote_classification(false) end,
  classified_remote = function() return remote_classification(true) end,
}
