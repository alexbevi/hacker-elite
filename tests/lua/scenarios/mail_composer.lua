-- SPDX-License-Identifier: GPL-3.0-or-later
local title, launch = "sendmail_title", "hud_sendmail"
local to, subject, body = "sendmail_to", "sendmail_subject", "sendmail_body box"
local file, clear, close = "sendmail_file", "sendmail_clear", "sendmail_close"

local function click(id)
  host.mouse(id, false)
end

local function key(name)
  host.key(name, false)
end

local function start()
  click("okbutton 0 0 127.0.0.1")
  host.tick(999)
end

local function open()
  start()
  click(launch)
end

local function reply()
  start()
  click("hud_message 0")
  click("email_reply")
end

local function edit()
  open()
  assert(host.exists(title) and not host.modal())
  assert(host.bounds(body, "y") == 275 and host.bounds(body, "w") == 273)
  assert(host.caption(to) == "Recipient" and host.caption(subject) == "Subject" and host.caption(body) == "Body")
  assert(host.caption(file) == "File: File_Copier")
  for _, id in ipairs({ to, subject, body }) do assert(host.editable(id)) end
  click("linksscreen_filter")
  host.move(to)
  host.text_input(" é")
  key("Backspace")
  assert(host.caption(to) == "Recipient " and host.saved("to") == "Recipient")
  host.preedit("é", 1, 1)
  key("Tab")
  assert(host.focus() == subject and host.caption(to) == "Recipient ")
  key("Return")
  assert(host.caption(subject) == "Subject\n")
  key("Tab")
  assert(host.focus() == body)
  key("Escape")
  host.text_input("a")
  host.preedit("é", 1, 1)
  host.advance(0)
  assert(host.caption(body) == "a")
  host.store()
  assert(host.saved("body") == "a" and host.claim(1) == "Captured claim")
  key("Escape")
  assert(host.caption(body) == "a")
  host.preedit("é", 1, 1)
  host.text_input("é")
  assert(host.caption(body) == "aé")
  host.preedit("é", 1, 1)
  host.move("linksscreen_filtertext")
  host.advance(0)
  assert(host.input_active())
  host.move(body)
  host.text_input(" retained")
  host.advance(0)
  click(file)
  assert(not host.modal() and host.exists("sendmail_file 0"))
  local visible = host.caption(body)
  click("hud_hardware")
  assert(not host.exists(title) and host.exists("hw_title"))
  assert(host.saved("body") == visible and host.saved("to") == "Recipient " and host.claim(1) == "Captured claim")
  click(launch)
  assert(host.caption(body) == visible)
  click("worldmap_smallmap")
  assert(not host.exists(title) and host.saved("body") == visible)
  click(launch)
  click(clear)
  for _, id in ipairs({ to, subject, body }) do assert(host.caption(id) == " ") end
  assert(host.caption(file) == "File: None attached" and host.saved("file") == "" and host.claim_count() == 0)
  click(close)
  assert(host.saved("to") == " " and host.saved("body") == " " and host.roundtrip())
  return nil
end

local function send_handoff()
  open()
  local send, reader = "sendmail_send", "email_title"
  local queued = host.saved("to") ~= "PLAYER"
  local editor, old_send = host.control(title), host.control(send)
  local expected_subject = queued and host.message("subject") or "Handoff subject"
  host.move(body)
  host.text_input(" edited")
  local visible = host.caption(body)
  assert(visible ~= host.saved("body") and host.unchanged())
  host.silent()

  host.reserve(reader)
  local foreign = host.control(reader)
  click(send)
  assert(host.modal() and host.diagnostic() ~= "", host.diagnostic())
  assert(host.control(title) == editor and host.control(send) == old_send and host.control(reader) == foreign)
  assert(host.caption(body) == visible and host.saved("body") == "Handoff body")
  assert(host.unchanged() and host.pending_count() == 0 and host.message_count() == 1 and host.silent())

  host.dismiss()
  host.release(reader)
  click(send)
  assert(not host.modal() and not host.exists(title) and host.exists(reader), host.diagnostic())
  assert(host.message_count() == (queued and 1 or 2) and host.pending_count() == (queued and 1 or 0))
  if queued then assert(host.pending_body() == visible and host.silent()) end
  host.store()
  assert(host.saved("to") == "" and host.saved("subject") == "" and host.saved("body") == "" and host.roundtrip())
  host.tick(3000)
  assert(host.contains(host.caption("email_subject"), expected_subject))
  if not queued then assert(host.contains(host.caption("email_body box"), visible)) end
  click(queued and "hud_message 0" or "hud_message 1")
  assert(not host.exists(reader) and not host.modal())
  return nil
end

local function limits()
  open()
  host.move(to)
  local maximum = string.rep("a", 127)
  host.text_input(maximum)
  host.text_input("é")
  assert(host.modal() and host.caption(to) == maximum)
  host.dismiss()
  host.move(body)
  local lines = {}
  for i = 0, 99 do lines[#lines + 1] = i .. "\n" end
  host.text_input(table.concat(lines))
  host.advance(0)
  click("scrolldown sendmail_body")
  host.move(body)
  key("Escape")
  host.advance(0)
  assert(host.caption(body) == "" and not host.modal())
  host.text_input("`")
  assert(host.modal() and host.caption(body) == "")
  host.dismiss()
  host.move(body)
  host.foreign_text("foreign")
  assert(host.caption(body) == "")
  local maximum_body = string.rep("word ", 6553) .. "abc"
  host.text_input(maximum_body)
  assert(host.caption(body) == maximum_body and not host.modal())
  return nil
end

local function failed_start()
  start()
  click("hud_status")
  local old = host.control("status_title")
  click(launch)
  assert(host.control("status_title") == old and not host.exists(title) and not host.exists(body))
  assert(host.modal() and host.diagnostic() ~= "")
  return nil
end

local function failed_clear()
  open()
  host.advance(0)
  click(clear)
  assert(host.caption(to) == "Kept" and host.unchanged() and host.modal() and host.diagnostic() ~= "")
  host.dismiss()
  host.tick(9000)
  assert(not host.modal() and host.diagnostic() == "")
  return nil
end

local function translated()
  open()
  host.advance(0)
  assert(host.caption(title) == "Courrier é")
  click(clear)
  assert(host.saved("file") == "" and host.caption(to) == " ")
  return nil
end

local function prefill()
  reply()
  local quoted = "RE your email\n'" .. host.message("subject") .. "'\n\n"
  assert(host.exists(title) and not host.exists("email_title"))
  assert(host.caption(to) == "Before" and host.caption(body) == "Before body" and host.unchanged())
  host.tick(0)
  assert(host.caption(to) == "" and host.caption(subject) == "" and host.caption(body) == "")
  host.tick(1)
  assert(host.caption(to) == host.message("sender") and host.caption(subject) == "")
  host.tick(50)
  assert(host.caption(subject) == "R")
  host.tick(599)
  assert(host.caption(subject) == "RE your email" and #host.caption(body) < #quoted)
  host.move(body)
  host.text_input(" typed")
  assert(host.caption(body):sub(-6) == " typed")
  host.set_speed(0)
  host.tick(48)
  assert(host.caption(body):sub(-6) ~= " typed")
  host.store()
  local partial = host.saved("body")
  assert(quoted:sub(1, #partial) == partial and #partial < #quoted and host.claim_count() == 0)
  host.advance(300)
  assert(host.caption(body) == quoted and host.saved("body") == partial)
  assert(host.message_count() == 1 and host.saved("file") ~= "")
  host.text_input(" kept")
  host.tick(99)
  assert(host.caption(body) == quoted .. " kept")
  click(close)
  assert(host.saved("body") == quoted .. " kept" and host.saved("to") == host.message("sender") and host.roundtrip())
  return nil
end

local function cancel()
  reply()
  host.tick(300)
  click(clear)
  host.tick(1600)
  assert(host.caption(body) == " " and host.saved("body") == " ")
  return nil
end

local function retire()
  reply()
  host.tick(300)
  local partial = host.caption(body)
  click("hud_hardware")
  host.tick(1600)
  click(launch)
  assert(host.caption(body) == partial and host.saved("body") == partial)
  return nil
end

local function reply_without_shortcut()
  reply()
  assert(host.exists("shortcut") and not host.exists(launch))
  assert(host.exists(title) and not host.exists("email_title") and not host.modal())
  host.tick(1200)
  assert(host.caption(to) == host.message("sender"))
  click(close)
  assert(not host.exists(title) and host.saved("to") == host.message("sender"))
  return nil
end

local function failed_reply()
  reply()
  assert(host.exists("email_title") and not host.exists(title) and host.unchanged())
  assert(host.modal() and host.diagnostic() ~= "")
  return nil
end

local function typed_reply()
  reply()
  host.move(body)
  host.text_input(" typed")
  for i = 1, 24 do
    host.advance(i == 1 and 48 or 50)
    host.validate(host.caption(body))
  end
  assert(host.caption(to) == host.message("sender"))
end

local function translated_reply()
  typed_reply()
  assert(host.caption(to) ~= host.message("from"))
  assert(host.caption(subject) == "Réponse é" and host.caption(body) == "Suite\n'Épreuve é'\n\n")
  return nil
end

local function empty_reply()
  typed_reply()
  assert(host.caption(body) == "body typed")
  return nil
end

local function long_reply()
  reply()
  host.tick(6350)
  assert(host.caption(subject) == string.rep("x", 127))
  return nil
end

local function replacement()
  reply()
  assert(not host.exists(title) and not host.exists("sendmail_send"))
  assert(host.bounds("compact_body box", "h") == 90)
  host.tick(10)
  assert(host.caption("compact_to") == host.message("sender"))
  assert(host.caption("compact_subject") ~= "RE your email")
  host.tick(10)
  assert(host.caption("compact_subject") == "RE your email")
  host.advance(10)
  assert(host.caption("compact_body box") == "RE your email\n'" .. host.message("subject") .. "'\n\n")
  host.move("compact_subject")
  key("Tab")
  assert(host.focus() == "compact_body box")
  key("Tab")
  assert(host.focus() == "compact_to")
  click("compact_file")
  assert(host.bounds("latest 0", "x") == 520 and not host.exists("latest 1"))
  assert(host.caption("latest 0") == "Second")
  click("latest 0")
  assert(host.saved("file") == "Second" and host.caption("compact_file") == "File: Second")
  click("compact_reset")
  assert(host.saved("file") == "" and host.caption("compact_to") == "")
  host.silent()
  click("compact_back")
  host.expect_close(45)
  assert(not host.exists("compact_subject") and host.roundtrip())
  return nil
end

local function reload()
  start()
  click("hud_mission 0")
  assert(host.exists("mission_title"))
  click("mission_reply")
  host.tick(150)
  local old_title, old_body = host.control(title), host.control(body)
  local old_clear = host.control(clear)
  local partial = host.caption(body)
  assert(#partial > 0 and host.caption(subject) ~= "Mission completed")
  click("sendmail_tto")
  click(file)
  local file_row, contact_row = "sendmail_file 0", "sendmail_addressbook 0"
  local old_file, old_contact = host.control(file_row), host.control(contact_row)
  assert(host.above(file_row, contact_row))
  host.move(body)
  host.preedit("é", 1, 1)
  assert(host.input_active() and host.caption(body) == partial)

  host.select_manifest("alternate-composer", "invalid")
  key("F5")
  assert(host.modal() and host.contains(host.diagnostic(), "Rejected Send Mail layout"))
  assert(host.control(title) == old_title and host.control(body) == old_body)
  assert(host.caption(body) == partial and host.exists("sendmail_file 0"))
  assert(not host.exists("partial_recipient") and host.unchanged())
  host.dismiss()
  host.move(body)
  host.preedit("é", 1, 1)

  host.select_manifest("alternate-composer", "invalid-preedit")
  key("F5")
  assert(host.modal() and host.contains(host.diagnostic(), "handle"))
  assert(host.control(body) == old_body and host.caption(body) == partial)
  host.dismiss()
  host.move(body)
  host.preedit("é", 1, 1)

  host.select_manifest("alternate-composer", "invalid-commit")
  key("F5")
  assert(host.modal() and host.contains(host.diagnostic(), "Composer committed text policy must return a boolean"))
  assert(host.control(body) == old_body and host.caption(body) == partial and host.exists("sendmail_file 0"))
  assert(host.unchanged())
  host.dismiss()
  host.move(body)
  host.preedit("é", 1, 1)

  host.select_manifest("alternate-composer", "invalid-picker-stack")
  key("F5")
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "Composer picker stack must name contacts or files"), diagnostic)
  assert(host.control(file_row) == old_file and host.control(contact_row) == old_contact)
  assert(host.control(body) == old_body and host.caption(body) == partial)
  assert(host.above(file_row, contact_row) and host.unchanged())
  host.dismiss()
  host.move(body)
  host.preedit("é", 1, 1)

  host.select_manifest("alternate-composer", "replacement")
  key("F5")
  local editor = "compact_body box"
  assert(host.diagnostic() == "" and not host.exists(title) and not host.exists("sendmail_file 0"))
  assert(host.caption(editor) == partial and host.focus() == editor and host.input_active())
  assert(host.exists("latest 0") and host.caption("compact_file") == "File: Mission notes")
  assert(host.above("compact_contact 0", "latest 0"))
  host.activate_retired(old_clear)
  assert(host.caption(editor) == partial and host.unchanged())

  host.tick(1600)
  local complete = host.caption(editor)
  assert(host.caption("compact_subject") == "Mission completed" and #complete > #partial)
  local accepted = complete .. "Evidence é`"
  host.text_input("Evidence é`")
  assert(host.caption(editor) == accepted and not host.modal())
  host.move("compact_subject")
  host.text_input("`")
  assert(host.modal() and host.caption("compact_subject") == "Mission completed")
  host.dismiss()
  host.move(editor)
  host.text_input("\1")
  assert(host.modal() and host.caption(editor) == accepted)
  host.dismiss()
  host.move(editor)
  host.preedit("é", 1, 1)
  key("Tab")
  assert(host.focus() == editor and host.input_active())
  key("Backspace")
  assert(host.focus() == editor and host.caption(editor) == accepted)
  key("Tab")
  assert(host.focus() == "compact_to")
  click("latest 0")
  click("compact_back")
  assert(host.saved("body") == accepted and host.saved("file") == "Mission notes")
  assert(host.claim_count() == 1 and host.contains(complete, host.claim(1)) and host.roundtrip())
  click(launch)
  assert(host.exists("compact_back") and host.caption(editor) == host.saved("body"))
  return nil
end

return {
  edit = edit, limits = limits, translated = translated, failed_start = failed_start, failed_clear = failed_clear,
  prefill = prefill, retire = retire, cancel = cancel, failed_reply = failed_reply, translated_reply = translated_reply,
  empty_reply = empty_reply, long_reply = long_reply, replacement = replacement, reload = reload,
  reply_without_shortcut = reply_without_shortcut, send_handoff = send_handoff
}
