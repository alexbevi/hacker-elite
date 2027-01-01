-- SPDX-License-Identifier: GPL-3.0-or-later
local notification, title, body = "hud_message 0", "email_title", "email_body box"
local reply, close, delete = "email_reply", "email_close", "email_delete"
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

local function colors(selected, color)
  for _, id in ipairs({ close, reply, delete }) do
    local pixel = host.rgb(host.bounds(id, "x") + 2, host.bounds(id, "y") + 2)
    assert(pixel == (selected == id and color or 0x0000ff))
  end
end

local function reader()
  open()
  assert(host.exists(title) and not host.modal())
  assert(host.bounds(title, "x") == 728 and host.bounds(body, "w") == 273)
  assert(host.caption("email_from") == "")
  host.advance(100)
  assert(host.caption("email_from") == "From : " .. host.display_from())
  assert(host.caption("email_date") == "Date : 01:02, 1-1-1970")
  local text = host.caption(body)
  local bank, gateway = host.link_name(1), host.link_name(2)
  assert(host.contains(text, "\n\nLinks included : \n- " .. bank .. "\n- " .. gateway .. "\n"))
  assert(host.contains(text, "\n\nCodes included : \n[" .. gateway .. "]\n- secret-a\n[" .. bank .. "]\n- secret-b\n"))
  local suffix = "\n\nAttached file: Survey {Analyzer}"
  assert(text:sub(-#suffix) == suffix)

  colors()
  for _, id in ipairs({ close, reply, delete }) do
    host.move(id)
    colors(id, 0xff0000)
    host.down(id)
    colors(id, 0x00ff00)
    host.interact("reset", "")
  end
  colors()
  click(reply)
  assert(host.exists(composer) and not host.exists(title) and not host.modal())
  click("sendmail_close")
  assert(not host.exists(title) and host.count() == 1 and host.unchanged())
  click(notification)
  local old = host.control(delete)
  click(notification)
  assert(not host.exists(title))
  click(notification)
  host.activate_retired(old)
  assert(host.exists(title) and host.count() == 1)
  click("hud_hardware")
  assert(not host.exists(title) and host.exists("hw_title"))
  click(notification)
  assert(not host.exists("hw_title") and host.exists(title))
  click("worldmap_smallmap")
  assert(not host.exists(title) and host.exists("worldmap_largemap"))
  click(notification)
  assert(host.exists(title) and host.exists("worldmap_largemap"))
  host.activate(delete)
  assert(host.count() == 1, "A reader mutated the inbox before publication")
  click("hud_hardware")
  assert(host.count() == 1 and host.exists("hw_title"), "A retired reader deleted its message")
  click(notification)
  host.silent()
  click(delete)
  host.expect_close(25)
  assert(host.count() == 0 and not host.exists(title) and not host.exists(notification))
  assert(host.restored_count() == 0)
  return nil
end

local function stale()
  open()
  host.tick(100)
  local first, second = host.identity(1), host.identity(2)
  assert(host.erase(first) and not host.erase(first))
  assert(host.count() == 1 and host.identity(1) == second)
  host.tick(1898)
  assert(host.exists(title))
  host.set_speed(0)
  host.tick(1001)
  assert(host.exists(title))
  host.set_speed(1)
  host.tick(1)
  assert(not host.exists(title) and host.count() == 1)
  click(notification)
  host.replace()
  local replacement = host.identity(1)
  click(delete)
  assert(host.identity(1) == replacement and not host.exists(title))
  host.tick(1)
  click(notification)
  host.activate(delete)
  host.replace()
  local after_queue = host.identity(1)
  host.move(title)
  assert(host.count() == 1 and host.identity(1) == after_queue and not host.exists(title))
  return nil
end

local function failed_delete()
  open()
  local reader, icon, id = host.control(title), host.control(notification), host.identity(1)
  host.silent()
  click(delete)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "Rejected prepared inbox change"), diagnostic)
  assert(host.unchanged() and host.count() == 1 and host.identity(1) == id)
  assert(host.control(title) == reader and host.control(notification) == icon and host.silent())
  host.dismiss()
  host.move(title)
  assert(not host.modal() and host.control(title) == reader and host.unchanged())
  click(notification)
  assert(not host.exists(title), "Failed deletion lost the active notification selection")
  return nil
end

local function delete_handoff()
  open()
  local reader, retired = host.control(title), host.control(delete)
  local survivor = host.identity(2)
  host.silent()
  click(delete)
  assert(not host.modal() and host.exists(title) and host.control(title) ~= reader, host.diagnostic())
  host.expect_close(25)
  assert(host.count() == 1 and host.identity(1) == survivor and host.restored_count() == 1)
  assert(not host.exists("hud_message 1") and host.draft_unchanged())
  host.activate_retired(retired)
  host.advance(4000)
  assert(host.count() == 1 and host.contains(host.caption("email_subject"), "Remaining message"))
  assert(host.contains(host.caption(body), "The second message stays in the inbox."))
  click(notification)
  assert(not host.exists(title) and host.identity(1) == survivor and not host.modal())
  return nil
end

local function failed_delete_handoff()
  open()
  local reader, action, icon = host.control(title), host.control(delete), host.control(notification)
  local first, second = host.identity(1), host.identity(2)
  host.silent()
  click(delete)
  assert(host.modal() and host.diagnostic() ~= "", host.diagnostic())
  assert(host.unchanged() and host.count() == 2 and host.identity(1) == first and host.identity(2) == second)
  assert(host.control(title) == reader and host.control(delete) == action and host.control(notification) == icon)
  assert(host.silent())
  host.dismiss()
  click(notification)
  assert(not host.exists(title) and not host.modal() and host.unchanged())
  return nil
end

local function scroll()
  open()
  host.tick(100)
  local first = host.frame_region(738, 300, 250, 398)
  click("scrolldown email_body")
  assert(host.frame_region(738, 300, 250, 398) ~= first)
  click("scrollup email_body")
  assert(host.frame_region(738, 300, 250, 398) == first)
  return nil
end

local function many_codes()
  open()
  local text = host.caption(body)
  assert(host.contains(text, "- sample-0\n") and host.contains(text, "- sample-255\n"))
  assert(host.unchanged())
  return nil
end

local function modal()
  open()
  host.tick(100)
  host.show_modal()
  host.replace()
  host.tick(1899)
  assert(host.exists(title))
  host.dismiss()
  host.tick(1)
  assert(not host.exists(title))
  return nil
end

local function unavailable()
  open()
  local old = host.control(title)
  click(reply)
  assert(host.modal() and host.control(title) == old and not host.exists(composer) and host.unchanged())
  assert(host.contains(host.diagnostic(), "no stored sender identity"))
  host.dismiss()
  click(close)
  assert(not host.exists(title))
  return nil
end

local function failure()
  start()
  click("hud_status")
  local old = host.control("status_title")
  click(notification)
  assert(host.control("status_title") == old and not host.exists(title) and not host.exists(body))
  assert(host.modal() and host.diagnostic() ~= "")
  return nil
end

local function translation()
  open()
  assert(host.caption(title) == "Courrier é")
  host.set_speed(0)
  for _ = 1, 99 do
    host.tick(1)
    local caption = host.valid_caption("email_from")
    assert(caption:sub(-2) ~= " e")
  end
  host.advance(1)
  assert(host.caption("email_from") == "From : Émetteur é")
  host.set_speed(1)
  click(delete)
  assert(host.count() == 0 and not host.exists(title))
  return nil
end

local function failed_reply()
  open()
  click(reply)
  assert(host.exists(title) and not host.exists(composer) and host.unchanged())
  assert(host.modal() and host.diagnostic() ~= "")
  host.dismiss()
  host.tick(9000)
  assert(not host.modal() and host.diagnostic() == "")
  return nil
end

local function stale_reply()
  open()
  host.replace()
  click(reply)
  assert(not host.exists(title) and not host.exists(composer) and host.draft_unchanged())
  return nil
end

local function replacement()
  open()
  assert(not host.exists(title) and not host.exists(delete) and host.exists("compact_back"))
  assert(host.bounds("compact_body box", "w") == 209)
  assert(host.caption("compact_body box") == "Subject : " .. host.subject())
  host.silent()
  click("compact_back")
  host.expect_close(40)
  click(notification)
  click("compact_quote")
  host.advance(1000)
  assert(host.caption("sendmail_to") == host.sender())
  assert(host.caption("sendmail_subject") == "Compact reply")
  assert(host.caption("sendmail_body box") == "RE your email\n'" .. host.display_from() .. "'\n\n")
  click("sendmail_close")
  click(notification)
  host.set_speed(0)
  host.tick(1)
  host.replace()
  host.tick(999 - host.millis() % 1000)
  assert(host.exists("compact_back"))
  host.tick(1)
  assert(not host.exists("compact_back") and host.count() == 1)
  return nil
end

local function reload()
  open()
  host.tick(100)
  local old_title, old_delete = host.control(title), host.control(delete)
  local old_icon = host.control(notification)
  local old_mission = host.control("hud_mission 0")
  local first, second = host.identity(1), host.identity(2)
  local function icon_pixel(id)
    return host.rgb(host.bounds(id, "x") + 1, host.bounds(id, "y") + 1)
  end
  host.move("hud_mission 0")
  assert(icon_pixel(notification) == 0x00dc00, "Bundled selection did not use the pressed texture")
  host.silent()

  host.select_manifest("alternate-mail", "invalid")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Rejected layout"))
  assert(host.control(title) == old_title and host.control(delete) == old_delete)
  assert(not host.exists("partial"))
  host.dismiss()
  host.key("Alt+F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Rejected notification strip"))
  assert(host.control(notification) == old_icon and host.control(title) == old_title)
  host.dismiss()

  for _, kind in ipairs({"message", "mission"}) do
    host.select_manifest("alternate-mail", "invalid-" .. kind .. "-tooltip")
    host.key("Alt+F5", false)
    assert(host.modal() and host.contains(host.diagnostic(), "Unknown notification tooltip field"))
    assert(host.control(notification) == old_icon and host.control("hud_mission 0") == old_mission)
    assert(host.control(title) == old_title and host.silent())
    host.dismiss()
  end

  host.select_manifest("alternate-mail", "replacement")
  host.down(notification)
  host.key("Alt+F5", false)
  assert(host.diagnostic() == "" and not host.exists(notification) and host.silent())
  assert(host.bounds("reload-message 0", "x") == 500 and host.bounds("reload-message 1", "x") == 530)
  assert(host.control(title) == old_title and host.identity(1) == first and host.identity(2) == second)
  host.release_at(501, 728)
  host.activate_retired(old_icon)
  assert(host.control(title) == old_title)
  host.move("reload-message 0")
  assert(host.tooltip("reload-message 0") == "Mail: " .. host.subject())
  host.move("reload-mission 0")
  local mission_tip = host.tooltip("reload-mission 0")
  assert(mission_tip:sub(1, 9) == "Mission: " and #mission_tip > 9)
  assert(icon_pixel("reload-message 0") == 0x0000dc, "Reload did not change the selected texture")
  assert(host.bounds("reload-mission 0", "x") == 560, "Legacy flow lost its mail offset")

  host.select_manifest("alternate-mail", "independent-strips")
  host.key("Alt+F5", false)
  assert(host.diagnostic() == "" and host.bounds("reload-mission 0", "x") == 620)
  assert(host.bounds("reload-message 0", "x") == 500 and host.bounds("reload-message 1", "x") == 530)
  assert(host.control(title) == old_title and host.identity(1) == first and host.identity(2) == second)
  assert(host.silent())
  local accepted_icon, accepted_mission = host.control("reload-message 0"), host.control("reload-mission 0")

  host.select_manifest("alternate-mail", "invalid-strip-offset")
  host.key("Alt+F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Unknown notification list"))
  assert(host.control("reload-message 0") == accepted_icon and host.control("reload-mission 0") == accepted_mission)
  assert(host.bounds("reload-mission 0", "x") == 620 and host.control(title) == old_title)
  assert(host.identity(1) == first and host.identity(2) == second and host.silent())
  host.dismiss()

  host.select_manifest("alternate-mail", "invalid-appearance")
  host.key("Alt+F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid notification appearance"))
  assert(host.control("reload-message 0") == accepted_icon and host.control(title) == old_title)
  host.dismiss()
  host.select_manifest("alternate-mail", "invalid-notice-dialog")
  host.key("Alt+F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "missing.notification.error"))
  assert(host.control("reload-message 0") == accepted_icon and host.control(title) == old_title)
  host.dismiss()
  assert(icon_pixel("reload-message 0") == 0x0000dc and host.silent())
  host.select_manifest("alternate-mail", "replacement")
  click("reload-message 0")
  assert(not host.exists(title))
  click("reload-message 0")
  local reopened_delete = host.control(delete)

  host.down(delete)
  host.key("F5", false)
  assert(host.diagnostic() == "" and host.exists("compact_back") and not host.exists(title))
  host.release_at(731, 226)
  host.activate_retired(reopened_delete)
  assert(host.exists("compact_back") and host.identity(1) == first and host.identity(2) == second)
  click("reload-message 0")
  assert(not host.exists("compact_back"))
  click("reload-message 1")
  assert(host.exists("compact_back") and host.contains(host.caption("compact_body box"), host.display_from()))
  local reader = host.control("compact_back")
  host.select_manifest("alternate-mail", "wrong-field")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Unknown message text field"))
  assert(host.control("compact_back") == reader and not host.exists("selected_text"))
  host.dismiss()

  host.select_manifest("alternate-mail", "named-field")
  host.key("F5", false)
  assert(not host.modal() and not host.exists("compact_back"))
  assert(host.contains(host.caption("selected_text"), host.display_from()))
  assert(host.identity(1) == first and host.identity(2) == second)
  assert(host.count() == 2)
  click("selected_reply")
  host.advance(1000)
  assert(host.exists(composer) and not host.exists("selected_text"))
  assert(host.caption("sendmail_to") == host.sender())
  assert(host.caption("sendmail_subject") == "Selected reply")
  assert(host.caption("sendmail_body box") == host.display_from())
  return nil
end

local function read_pack_notice(subject, text)
  assert(host.count() == 2 and not host.exists("hud_message 2"))
  click("hud_message 1")
  host.advance(1000)
  assert(host.caption("email_from") == "From : Survey desk")
  assert(host.caption("email_subject") == "Subject : " .. (subject or "Survey reminder"))
  assert(host.contains(host.caption(body), text or "The new survey is ready."))
  click(reply)
  assert(host.modal() and not host.exists(composer))
  assert(host.contains(host.diagnostic(), "no stored sender identity"))
  return nil
end

local function dispatch_pack_notice()
  start()
  assert(host.count() == 1 and not host.exists("hud_message 1"))
  host.step_game_date(1)
  host.tick(1)
  return read_pack_notice()
end

local function restore_pack_notice()
  start()
  host.step_game_date(180)
  host.tick(1)
  return read_pack_notice()
end

local function request_pack_notice()
  local launcher = host.control("open_survey")
  click("open_unregistered")
  assert(host.modal() and host.control("open_survey") == launcher and host.unchanged())
  assert(host.contains(host.diagnostic(), "desktop form is not registered"))
  host.dismiss()
  click("open_survey")
  assert(host.count() == 1 and host.caption("request_survey") == "Request survey")
  assert(not host.exists("open_survey"))
  local request = host.control("request_survey")
  click("foreign_request")
  assert(host.modal() and host.unchanged())
  assert(host.diagnostic() ~= "")
  host.dismiss()
  click("request_survey")
  assert(host.count() == 1 and not host.modal())
  host.key("Escape", true)
  assert(host.control("request_survey") == request)
  host.key("Escape", false)
  assert(not host.exists("request_survey") and host.control("open_survey") ~= launcher)
  host.activate_retired(request)
  assert(host.exists("open_survey") and not host.modal())
  return nil
end

local function dispatch_notice_after(delay, subject, text)
  assert(host.count() == 1 and not host.exists("hud_message 1"))
  host.step_game_date(delay)
  host.tick(1)
  assert(host.count() == 1)
  host.step_game_date(1)
  host.tick(1)
  return read_pack_notice(subject, text)
end

local function dispatch_requested_notice()
  return dispatch_notice_after(60)
end

local function request_edited_notice()
  click("open_survey")
  assert(host.count() == 1 and host.caption("request_survey") == "Request revised survey")
  assert(host.bounds("request_survey", "x") == 230 and not host.exists("open_survey"))
  click("request_survey")
  assert(host.count() == 1 and not host.modal())
  host.key("Escape", false)
  assert(host.exists("open_survey") and not host.exists("request_survey"))
  return nil
end

local revised_notice_body = "The revised survey is ready. It has 2 sections."

local function dispatch_migrated_notice()
  return dispatch_notice_after(60, "Survey revision", revised_notice_body)
end

local function dispatch_edited_notice()
  return dispatch_notice_after(120, "Survey revision", revised_notice_body)
end

local function read_edited_notice()
  host.step_game_date(180)
  host.tick(1000)
  return read_pack_notice("Survey revision", revised_notice_body)
end

return {
  reader = reader, stale = stale, failed_delete = failed_delete, scroll = scroll, many_codes = many_codes,
  delete_handoff = delete_handoff, failed_delete_handoff = failed_delete_handoff,
  modal = modal, unavailable = unavailable,
  failure = failure, translation = translation, failed_reply = failed_reply,
  stale_reply = stale_reply, replacement = replacement, reload = reload,
  dispatch_pack_notice = dispatch_pack_notice, restore_pack_notice = restore_pack_notice,
  request_pack_notice = request_pack_notice, dispatch_requested_notice = dispatch_requested_notice,
  request_edited_notice = request_edited_notice, dispatch_edited_notice = dispatch_edited_notice,
  dispatch_migrated_notice = dispatch_migrated_notice,
  read_edited_notice = read_edited_notice
}
