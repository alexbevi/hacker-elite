-- SPDX-License-Identifier: GPL-3.0-or-later
local body = "personal-mail-body"
local view = "personal-mail-view "
local cancel = "personal-mail-cancel "
local subject = "personal-mail-subject "

local function reload(name)
  host.manifest(name)
  host.key("F5", false)
end

local function reopen(back)
  host.click(back)
  host.frames(12)
  host.click("plot-personal_topic mail")
end

local function rejected(control, reason)
  local saved = host.record()
  local identity = host.control(control)
  host.click(control)
  assert(host.modal() and host.contains(host.diagnostic(), reason))
  host.dismiss()
  assert(host.record() == saved and host.control(control) == identity)
end

local function send_and_replace()
  local count = host.message_count()
  host.due_scene(2, 10, false)
  host.frames(1)
  assert(host.message_count() == count + 1 and host.outgoing_pending(1))
end

local function replacement_actions(back)
  reload("mail-actions")
  rejected(cancel .. 20, "Repeated personal mail action")
  local saved = host.record()
  host.click(view .. 10)
  assert(host.exists("personal-mail-page-down") and host.exists(body))
  assert(not host.modal() and host.record() == saved and host.authorized())
  reload("original")
  host.click(back)
  assert(host.exists(view .. 10) and host.exists(view .. 20) and host.record() == saved)
end

local function read_messages(back)
  local first, second = host.outgoing(1), host.outgoing(2)
  assert(host.caption(subject .. 10) == "Weather dispatch")
  host.click(view .. 10)
  assert(host.caption("personal-mail-recipient") == "To dispatch@fixture.test")
  assert(host.caption(body) == "The noon readings are ready." and not host.exists("personal-mail-page-down"))
  assert(host.outgoing(1) == first and host.outgoing(2) == second)
  host.pause(true)
  host.key("Return", false)
  assert(host.exists(body))
  host.click(back)
  host.pause(false)
  host.click(view .. 20)
  local start = host.image_record(body)
  host.click("personal-mail-page-down")
  host.click("personal-mail-page-down")
  local later = host.image_record(body)
  assert(later ~= start)

  reload("mail")
  assert(host.image_record("preview-body") == later)
  rejected("past-end", "Invalid text offset")
  rejected("preview-cancel", "Invalid personal mail command")
  local current = host.control("preview-body")
  reload("bad-mail")
  assert(host.modal() and host.contains(host.diagnostic(), "Rejected layout"))
  host.dismiss()
  assert(host.control("preview-body") == current and host.image_record("preview-body") == later)
  send_and_replace()
  assert(host.image_record("preview-body") == later)
  reload("original")
  assert(host.image_record(body) == later)
  host.click("personal-mail-page-up")
  host.click("personal-mail-page-up")
  assert(host.image_record(body) == start and host.outgoing(2) == second)
  host.key("Keypad Enter", false)
  assert(not host.exists(view .. 10) and host.exists(view .. 20))
  reopen(back)
end

local function cancel_copies(back)
  reload("mail")
  local saved, control = host.record(), host.control("preview-cancel")
  host.reserve("only-row")
  host.click("preview-cancel")
  assert(host.modal() and host.contains(host.diagnostic(), "only-row"))
  host.dismiss()
  assert(host.record() == saved and host.control("preview-cancel") == control)
  host.release("only-row")
  reload("original")

  local first = host.outgoing(1)
  assert(host.prepare_cancel(20))
  host.click(cancel .. 20)
  assert(not host.commit_cancel() and host.outgoing_count() == 2 and host.outgoing(1) == first)
  assert(host.outgoing_id(2) == 20 and host.outgoing_status(2) == "cancelled" and host.outgoing_extra(2) == 1)
  assert(not host.exists(cancel .. 20) and not host.exists(view .. 20) and not host.exists(subject .. 20))
  reload("mail-actions")
  rejected(view .. 10, "Invalid personal mail command")
  reload("mail")
  assert(host.exists("preview-row 10") and not host.exists("preview-row 20"))
  rejected("preview-cancel", "Invalid personal mail command")
  reload("original")
  host.click(view .. 10)
  host.click(back)
  host.frames(1)
  assert(not host.exists(cancel .. 20))
  reopen(back)
  assert(host.exists(cancel .. 20) and host.outgoing_extra(2) == 1)
  host.click(cancel .. 20)
  assert(not host.outgoing_pending(2) and not host.exists(cancel .. 20))
end

local function deliver(back)
  reload("mail")
  send_and_replace()
  assert(host.exists("preview-cancel") and not host.exists("preview-row 10"))
  reload("original")
  assert(not host.exists(view .. 10) and not host.exists(cancel .. 10))
  local first, second = host.outgoing(1), host.outgoing(2)
  reopen(back)
  host.click(view .. 10)
  send_and_replace()
  assert(not host.exists(body) and not host.exists(view .. 10) and not host.exists(cancel .. 10))
  assert(host.outgoing(1) == first and host.outgoing(2) == second)
  reopen(back)
  host.click(view .. 10)
  assert(host.prepare_cancel(10))
  host.due_scene(2, 6, false)
  host.snapshot()
  assert(not host.prepare_update() and host.same_world())
  host.due_scene(2, 7, true)
  local count = host.message_count()
  assert(host.prepare_update() and host.outgoing_pending(1) and host.message_count() == count)
  host.commit_update()
  assert(not host.commit_cancel() and host.outgoing_status(1) == "sent")
  assert(host.outgoing_status(2) == "cancelled" and host.message_count() == count + 1)
  host.frames(1)
end

local function replay()
  assert(host.next_scene(2, 8))
  host.due_scene(2, 8, true)
  local first, second, count = host.outgoing(1), host.outgoing(2), host.message_count()
  host.snapshot()
  assert(host.prepare_update())
  host.commit_update()
  assert(host.outgoing_count() == 2 and host.outgoing(1) == first and host.outgoing(2) == second)
  assert(host.message_count() == count and host.same_codes())
end

local function new_row(back)
  host.due_scene(2, 11, false)
  host.frames(2)
  assert(host.outgoing_count() == 3 and host.outgoing_id(3) == 30 and host.outgoing_pending(3))
  assert(not host.exists(view .. 30) and not host.exists(cancel .. 30))
  reload("original")
  assert(not host.exists(view .. 30))
  reopen(back)
  assert(host.caption(subject .. 30) == "Weather dispatch" and host.exists(cancel .. 30))
  host.click(view .. 30)
  assert(host.caption(body) == "The noon readings are ready.")
  host.click(back)
end

local function rotate(address)
  local count = host.log_count(address)
  host.due_scene(2, 3, false)
  assert(host.prepare_update())
  host.commit_update()
  assert(host.authorized() and host.log_count(address) == count + 1)
  host.due_scene(2, 2, false)
  assert(host.prepare_update() and host.authorized())
  host.commit_update()
  assert(not host.authorized() and host.connected() and host.challenge(address, "rotated-personal-key", 55))
end

local function mail(name, address)
  local restore = name == "restore"
  local back = "messagescreen_click 1 " .. address
  assert(host.outgoing_count() == 2 and host.outgoing_id(1) == 10 and host.outgoing_id(2) == 20)
  assert(host.outgoing_status(1) == (restore and "sent" or "pending"))
  assert(host.outgoing_status(2) == (restore and "cancelled" or "pending"))
  assert(host.outgoing_extra(2) == (restore and 0 or 1))
  if restore then
    replay()
  else
    replacement_actions(back)
    read_messages(back)
    cancel_copies(back)
    deliver(back)
  end
  assert(not host.exists(body) and not host.exists(view .. 10))
  assert(not host.exists(view .. 20) and not host.exists(cancel .. 20))
  if restore then new_row(back) end
  host.key("Return", false)
  assert(host.caption("menuscreen_subtitle") == "Personal workspace" and host.authorized())
  if restore then rotate(address) end
  host.home()
  assert(not host.authorized())
  return nil
end

return { mail = mail }
