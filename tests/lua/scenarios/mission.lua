-- SPDX-License-Identifier: GPL-3.0-or-later
local notification, title, body = "hud_mission 0", "mission_title", "mission_details box"
local close, reply, abandon = "mission_close", "mission_reply", "mission_abandon"
local composer = "sendmail_title"

local function click(id)
  host.mouse(id, false)
end

local function start()
  click("okbutton 0 0 127.0.0.1")
  host.tick(999)
end

local function open()
  start()
  click(notification)
end

local function bounds(id, x, y, w, h)
  assert(host.bounds(id, "x") == x and host.bounds(id, "y") == y)
  assert(host.bounds(id, "w") == w and host.bounds(id, "h") == h)
end

local function footer()
  local buttons = { close, reply, abandon }
  local function colors(selected, color)
    for i, id in ipairs(buttons) do
      assert(host.rgb(730 + 97 * (i - 1), 705) == (selected == id and color or 0x0000ff))
    end
  end
  colors()
  for i, id in ipairs(buttons) do
    bounds(id, 728 + 97 * (i - 1), 703, 95, 15)
    host.move(id)
    colors(id, 0xff0000)
    host.down(id)
    colors(id, 0x00ff00)
    host.interact("reset", "")
  end
end

local function check_claim()
  host.store()
  assert(host.claim_matches())
  assert(host.draft("to") == host.field("contact"))
end

local function details()
  local original = host.record()
  open()
  bounds(title, 728, 190, 289, 15)
  bounds(body, 728, 285, 273, 413)
  assert(host.caption("mission_employer") == "")
  host.tick(100)
  assert(host.caption("mission_employer") == "Employer : Uplink")
  assert(host.caption("mission_payment") == "Payment : 0 credits")
  local description = host.field("description")
  assert(host.caption("mission_description") ~= description)
  host.tick(100)
  assert(host.caption("mission_description") == description)
  assert(host.caption(body) == host.field("details") .. "\n\nLinks included : \n- " .. host.field("link") .. "\n")
  footer()
  click(abandon)
  assert(host.caption(abandon) == "! ABANDON !" and not host.modal() and host.record() == original)
  local retired = host.control(abandon)
  click(close)
  assert(not host.exists(title) and not host.exists(body))
  click(notification)
  host.activate_retired(retired)
  assert(host.caption(abandon) == "Abandon" and host.record() == original)
  click(notification)
  assert(not host.exists(title))
  click(notification)
  click("hud_hardware")
  assert(not host.exists(title) and host.exists("hw_title"))
  click(notification)
  click("worldmap_smallmap")
  assert(not host.exists(title) and host.exists("worldmap_largemap"))
  click(notification)
  click("hud_message 0")
  assert(not host.exists(title) and host.exists("email_title"))
  click(notification)
  assert(not host.exists("email_title"))
  click(reply)
  assert(host.exists(composer) and not host.exists(title) and not host.modal())
  host.store()
  assert(host.claim_matches() and host.evaluate(host.draft("body")) == "unmatched")
  host.tick(2000)
  check_claim()
  assert(host.draft("subject") == "Mission completed")
  assert(host.draft("body") == "I have completed the following mission:\n" .. description ..
    "\n\nPlease credit my account with the remaining payment ASAP.\nAdditional requested data:\n")
  assert(host.number("messages") == 1 and host.number("missions") == 1 and host.number("balance") == 3000)
  return nil
end

local function translated_claim()
  open()
  click(reply)
  host.tick(2000)
  check_claim()
  assert(host.contains(host.draft("body"), host.field("description")))
  return nil
end

local function reload_claim()
  start()
  click("hud_sendmail")
  host.store()
  assert(host.evaluate(host.draft("body")) == "completed")
  assert(host.evaluate("edited reply without the mission description") == "unmatched")
  return nil
end

local function stale()
  open()
  host.tick(100)
  host.shift()
  host.tick(1898)
  assert(host.exists(title))
  host.set_speed(0)
  host.tick(1001)
  assert(host.exists(title))
  host.set_speed(1)
  host.tick(1)
  assert(not host.exists(title))
  click(notification)
  host.shift()
  click(reply)
  assert(not host.exists(title) and not host.exists(composer))
  return nil
end

local function poll_reload()
  open()
  host.tick(100)
  host.set_speed(0)
  host.tick(1000)

  host.select_manifest("alternate-mission", "paused-poll")
  host.key("F5", false)
  local accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  local reader = host.control(title)
  host.select_manifest("alternate-mission", "invalid-poll")
  host.key("F5", false)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "View poll policy must return a boolean"), diagnostic)
  assert(host.control(title) == reader)
  host.dismiss()

  host.shift()
  local record = host.record()
  host.tick(850)
  assert(host.exists(title) and host.control(title) == reader)
  host.tick(150)
  assert(not host.exists(title) and host.record() == record and not host.modal(), host.diagnostic())
  return nil
end

local function localized()
  start()
  click("hud_hardware")
  local previous = host.control("hw_title")
  click(notification)
  local variant = host.variant()
  if variant == "translation" then
    host.set_speed(0)
    host.advance(200)
    assert(host.caption(title) == "Contrat é" and host.caption("mission_employer") == "Employer : Société é")
    click("scrolldown mission_details")
    host.advance(1)
  elseif variant == "fallback" then
    assert(host.caption(title) == "MISSION" and not host.modal())
    host.advance(200)
  elseif variant == "bad-reply" then
    local old = host.control(title)
    click(reply)
    assert(host.modal() and host.diagnostic() ~= "" and host.control(title) == old and not host.exists(composer))
  else
    assert(host.modal() and host.diagnostic() ~= "")
    assert(host.control("hw_title") == previous and not host.exists(title))
  end
  return nil
end

local function replacement()
  open()
  assert(host.caption("summary") == host.field("description"))
  assert(not host.exists(title) and not host.exists(abandon))
  host.silent()
  click("summary_back")
  host.expect_close(40)
  click(notification)
  click("summary_claim")
  host.advance(1000)
  check_claim()
  assert(host.draft("subject") == "MISSION" and host.draft("body") == host.field("description"))
  click("sendmail_close")
  click(notification)
  host.set_speed(0)
  host.tick(1)
  host.shift()
  host.tick(999 - host.millis() % 1000)
  assert(host.exists("summary"))
  host.tick(1)
  assert(not host.exists("summary"))
  return nil
end

local function timed()
  start()
  click("hud_mission 1")
  host.tick(99)
  click(abandon)
  assert(host.caption(abandon) == "! ABANDON !" and host.number("missions") == 3)
  click(abandon)
  assert(host.number("missions") == 2, host.diagnostic())
  return nil
end

local function consequences()
  local original = host.record()
  local custom = host.variant() == "custom"
  assert(not host.exists(notification) and not host.exists(title))
  assert(host.number("missions") == 0 and host.number("messages") == 3)
  assert(host.number("rating") == 2 and host.number("score") == (custom and 5 or 4))
  assert(host.number("balance") == (custom and 3017 or 3000))
  click("hud_status")
  host.tick(6000)
  local rating = "Rating: Beginner"
  assert(host.caption("status_uplinkrating"):sub(-#rating) == rating)
  click("hud_finance")
  host.tick(6000)
  assert(host.caption("finance_balance") == (custom and "Balance : 3017 credits" or "Balance : 3000 credits"))
  click("hud_message 2")
  host.advance(6000)
  assert(host.caption("email_from") == "From : " .. host.field("from"))
  assert(host.contains(host.caption("email_subject"), "Mission FAILED"))
  assert(host.contains(host.caption("email_body box"), "You abandoned the mission."))
  local sender = host.variant() == "campaign-contact" and "survey-team@example.test" or host.field("company")
  assert(host.field("sender") == sender and not host.modal() and host.record() == original)
end

local function resumed()
  start()
  consequences()
  return nil
end

local function notification_handoff()
  open()
  host.tick(200)
  local mail = "email_title"
  local original, reader = host.record(), host.control(title)
  host.silent()
  click(abandon)
  assert(host.caption(abandon) == "! ABANDON !")
  local confirmation = host.control(abandon)

  host.reserve(mail)
  local foreign = host.control(mail)
  click(abandon)
  assert(host.modal() and host.diagnostic() ~= "", host.diagnostic())
  assert(host.control(title) == reader and host.control(abandon) == confirmation)
  assert(host.caption(abandon) == "! ABANDON !" and host.control(mail) == foreign)
  assert(host.record() == original and not host.exists("hud_message 2") and host.silent())

  host.dismiss()
  host.release(mail)
  click(abandon)
  assert(not host.modal() and not host.exists(title) and not host.exists(notification), host.diagnostic())
  assert(host.exists(mail) and host.number("missions") == 0 and host.number("messages") == 3)
  assert(host.cues(25) == "sounds/close.wav sounds/newmail.wav sounds/newmail.wav")
  host.advance(6000)
  assert(host.contains(host.caption("email_subject"), "Mission FAILED"))
  assert(host.contains(host.caption("email_body box"), "You abandoned the mission."))

  local committed = host.record()
  click("hud_message 2")
  assert(not host.exists(mail) and host.record() == committed and not host.modal())
  return nil
end

local function failure()
  open()
  host.tick(200)
  local original, old = host.record(), host.control(title)
  local logs = host.number("logs")
  click("hud_speed 0")
  assert(host.number("speed") == 0 and host.modal())
  local paused = host.record()
  click(abandon)
  host.clock(100000)
  host.tick(97)
  assert(host.record() == paused and host.caption(abandon) == "Abandon")
  click("msgbox_close")
  click(abandon)
  assert(host.record() == original and host.caption(abandon) == "! ABANDON !")
  click("hud_speed 0")
  click(abandon)
  assert(host.modal() and host.record() == paused)
  click("msgbox_close")
  host.silent()
  local variant = host.variant()
  if variant == "stale" then
    host.shift()
    local shifted = host.record()
    click(abandon)
    assert(not host.exists(title) and not host.modal() and host.record() == shifted)
    return nil
  end
  if variant == "preflight" then host.reserve("hud_message 1") end
  click(abandon)
  if variant == "preflight" or variant == "error" or variant == "unsupported" then
    assert(host.modal() and host.diagnostic() ~= "" and host.control(title) == old)
    assert(host.record() == original and host.silent())
    click("msgbox_close")
    assert(not host.modal() and host.record() == original)
    if variant ~= "preflight" then return nil end
    host.release("hud_message 1")
    click(abandon)
  end
  assert(not host.modal() and host.number("logs") == logs + (variant == "custom" and 1 or 0))
  assert(host.cues(25) == "sounds/close.wav sounds/newmail.wav sounds/newmail.wav")
  local published = host.record()
  host.tick(194)
  assert(host.record() == published and host.silent())
  consequences()
  return nil
end

local function reload_confirmation()
  local original = host.record()
  open()
  click(abandon)
  local confirmation = host.control(abandon)
  assert(host.caption(abandon) == "! ABANDON !")

  host.select_manifest("alternate-mission", "replacement")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Replacement omits the active alternate caption"))
  assert(host.control(abandon) == confirmation and not host.exists("summary"))
  host.dismiss()

  host.select_manifest("alternate-mission", "original")
  host.key("F5", false)
  assert(host.diagnostic() == "" and host.control(abandon) ~= confirmation)
  assert(host.caption(abandon) == "! ABANDON !" and host.record() == original)
  host.activate_retired(confirmation)
  assert(not host.modal() and host.record() == original)

  host.select_manifest("alternate-mission", "reset-confirmation")
  host.key("F5", false)
  assert(host.diagnostic() == "" and host.caption(abandon) == "Abandon" and host.record() == original)
  local reset = host.control(abandon)
  host.select_manifest("alternate-mission", "force-confirmation")
  host.key("F5", false)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "Reload cannot create an active alternate caption"), diagnostic)
  assert(host.control(abandon) == reset and host.caption(abandon) == "Abandon" and host.record() == original)
  host.dismiss()
  click(abandon)
  assert(host.caption(abandon) == "! ABANDON !" and host.record() == original)

  click(close)
  click(notification)
  assert(host.caption(abandon) == "Abandon")
  host.select_manifest("alternate-mission", "replacement")
  host.key("F5", false)
  assert(host.diagnostic() == "" and host.exists("summary") and host.record() == original)

  local reader = host.control("summary")
  host.select_manifest("alternate-mission", "wrong-field")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Unknown mission text field"))
  assert(host.control("summary") == reader and host.record() == original)
  host.dismiss()

  host.select_manifest("alternate-mission", "incomplete-reply")
  host.key("F5", false)
  local before_reply = host.control("selected_text")
  click("selected_reply")
  assert(host.modal() and host.contains(host.diagnostic(), "Incomplete reply composition"))
  assert(host.control("selected_text") == before_reply and not host.exists(composer))
  assert(host.record() == original)
  host.dismiss()

  host.select_manifest("alternate-mission", "named-field")
  host.key("F5", false)
  assert(not host.modal() and not host.exists("summary"))
  assert(host.caption("selected_text") == host.field("description"))
  assert(host.record() == original)
  click("selected_reply")
  host.tick(2000)
  assert(host.exists(composer) and not host.exists("selected_text"))
  check_claim()
  assert(host.draft("subject") == "Selected reply" and host.draft("body") == host.field("employer"))
  assert(host.evaluate(host.draft("body")) == "unmatched")

  click("sendmail_close")
  click(notification)
  host.select_manifest("alternate-mission", "invalid-prefill")
  host.key("F5", false)
  local accepted_reader, accepted_world = host.control("selected_text"), host.record()
  click("selected_reply")
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid notification reply prefill"))
  assert(host.control("selected_text") == accepted_reader and host.record() == accepted_world)
  assert(not host.exists(composer))
  host.dismiss()

  host.select_manifest("alternate-mission", "blank-prefill")
  host.key("F5", false)
  click("selected_reply")
  host.tick(2000)
  assert(host.exists(composer) and not host.modal())
  host.store()
  assert(host.draft("to") == "" and host.claim_count() == 0)
  assert(host.draft("subject") == "Selected reply" and host.draft("body") == host.field("employer"))
  return nil
end

local function invalid_reader_form()
  open()
  host.set_speed(0)
  click(abandon)
  local reader, action, label = host.control(title), host.control(reply), host.caption(abandon)
  local before = host.record()
  click("hud_message 0")
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "cannot request a data source or parent"), diagnostic)
  assert(host.control(title) == reader and host.control(reply) == action and host.caption(abandon) == label)
  assert(not host.exists("email_title") and host.record() == before)
  host.dismiss()
  click(reply)
  assert(host.exists(composer) and not host.exists(title) and not host.modal())
  host.tick(2000)
  check_claim()
  return nil
end

return {
  invalid_reader_form = invalid_reader_form, reload_confirmation = reload_confirmation,
  details = details, translated_claim = translated_claim, reload_claim = reload_claim,
  stale = stale, poll_reload = poll_reload, localized = localized, replacement = replacement, timed = timed,
  failure = failure, resumed = resumed, notification_handoff = notification_handoff
}
