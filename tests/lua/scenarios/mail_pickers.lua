-- SPDX-License-Identifier: GPL-3.0-or-later
local address = { button = "sendmail_tto", prefix = "sendmail_addressbook ", field = "sendmail_to" }
local file = { button = "sendmail_file", prefix = "sendmail_file ", field = "sendmail_file" }
local to, subject, body = "sendmail_to", "sendmail_subject", "sendmail_body box"
local contact, attachment = address.prefix .. "0", file.prefix .. "0"

local function click(id)
  host.mouse(id, false)
end

local function start()
  click("okbutton 0 0 127.0.0.1")
  host.tick(999)
end

local function open(picker)
  start()
  click("hud_sendmail")
  click(picker.button)
end

local function movement(picker, labels, x, y, width, halfway, step)
  for i, label in ipairs(labels) do
    local id = picker.prefix .. (i - 1)
    assert(host.caption(id) == label)
    assert(host.bounds(id, "x") == x and host.bounds(id, "y") == y)
    assert(host.bounds(id, "w") == width and host.bounds(id, "h") == 15)
  end
  host.advance(82)
  local second, third = picker.prefix .. "1", picker.prefix .. "2"
  assert(host.bounds(second, "y") == halfway and host.bounds(third, "y") == halfway)
  host.set_speed(0)
  host.tick(250)
  assert(host.bounds(second, "y") == y + step and host.bounds(third, "y") == y + 2 * step)
end

local function retire()
  click("hud_hardware")
  host.tick(695)
  assert(not host.exists(attachment) and not host.exists(contact) and host.exists("hw_title"))
end

local function contacts()
  open(address)
  movement(address, { "first", "second", "first" }, 578, 210, 140, 219, 20)
  host.swap_contacts()
  click(address.prefix .. "1")
  assert(not host.exists(contact) and host.caption(to) == "Before")
  host.tick(0)
  assert(host.caption(to) == "")
  host.tick(300)
  assert(host.caption(to) == "second" and host.caption(subject) == "Subject")
  assert(host.caption(body) == "Body" and host.saved("file") ~= "")
  click(address.button)
  host.tick(500)
  assert(host.caption(contact) == "second")
  click(address.button)
  assert(not host.exists(contact) and host.exists("linksscreen_link 0"))
  click(address.button)
  click("sendmail_clear")
  assert(host.exists(contact) and host.caption(to) == " ")
  retire()
  assert(host.saved("to") == " " and host.roundtrip())
  return nil
end

local function background(id, color)
  assert(host.rgb(host.bounds(id, "x") + 2, host.bounds(id, "y") + 2) == color, id)
end

local function rows(selected, color)
  for i = 0, 2 do
    background(file.prefix .. i, i == selected and color or 0x0000ff)
  end
end

local function files()
  start()
  click("hud_sendmail")
  assert(host.caption(file.button) == "File: B")
  click(file.button)
  movement(file, { "A", "B", "A" }, 598, 683, 120, 675, -17)
  rows()
  for _, id in ipairs({ file.button, "sendmail_close", "sendmail_clear", "sendmail_send" }) do
    background(id, 0x0000ff)
  end
  for i = 0, 2 do
    host.interact("hover", file.prefix .. i)
    rows(i, 0xff0000)
    host.interact("press", file.prefix .. i)
    rows(i, 0x00ff00)
    host.interact("reset", "")
  end
  click(address.button)
  host.tick(567)
  rows()
  background(contact, 0x0000ff)
  click(file.prefix .. "2")
  assert(not host.exists(attachment) and host.exists(contact))
  assert(host.saved("to") == "Before" and host.saved("subject") == "Subject" and host.saved("body") == "Body")
  assert(host.claim(1) == "Retained claim" and host.saved("file") == "A" and host.caption(file.button) == "File: A")
  assert(host.copied() and host.roundtrip())
  assert(host.erase_source() and host.copied() and host.caption(file.button) == "File: A")
  click(file.button)
  host.tick(500)
  click("sendmail_clear")
  assert(host.exists(attachment) and host.exists(contact) and host.saved("file") == "")
  assert(host.caption(file.button) == "File: None attached" and host.caption(body) == " ")
  click(file.button)
  assert(not host.exists(attachment) and host.exists(contact))
  click(file.button)
  retire()
  return nil
end

local function empty(picker, label)
  return function()
    open(picker)
    host.advance(500)
    local row = picker.prefix .. "0"
    if picker == file then background(row, 0x0000ff) end
    assert(host.caption(row) == label and host.tooltip(row) == "" and not host.exists(picker.prefix .. "1"))
    click(row)
    host.tick(299)
    assert(host.exists(row) and host.unchanged())
    if picker == address then assert(host.caption(to) == "Kept") end
    click(picker.button)
    assert(not host.exists(row))
    return nil
  end
end

local function failed()
  assert(host.modal() and host.diagnostic() ~= "" and host.unchanged())
end

local function bad_rows(picker)
  return function()
    open(picker)
    assert(not host.exists(picker.prefix .. "0"))
    failed()
    return nil
  end
end

local function choose(picker, expected, translation)
  return function()
    open(picker)
    host.advance(500)
    local row = picker.prefix .. "0"
    if translation then assert(host.caption(row) == "Choix é " .. translation) end
    click(row)
    host.advance(700)
    assert(host.caption(picker.field) == expected)
    if translation then
      assert(not host.exists(row))
      if picker == file then assert(host.saved("file") == translation) end
    else
      assert(host.exists(row))
      failed()
    end
    return nil
  end
end

local function changed(version)
  return function()
    open(file)
    host.tick(500)
    host.change_bank()
    click(file.prefix .. "1")
    assert(host.saved("file") == "B" and host.version() == version and host.caption(file.button) == "File: B")
    return nil
  end
end

local function reply(picker, destination)
  return function()
    start()
    click("hud_message 0")
    click("email_reply")
    host.tick(100)
    local recipient, title, text = host.caption(to), host.caption(subject), host.caption(body)
    click(picker.button)
    click(picker.prefix .. "0")
    if picker == file then
      assert(host.saved("to") == recipient and host.saved("subject") == title and host.saved("body") == text)
    end
    host.tick(898)
    if picker == address then assert(host.caption(to) == "chosen") end
    local prefix = "RE your email\n'"
    assert(host.caption(subject) == "RE your email" and host.caption(body):sub(1, #prefix) == prefix)
    click(picker.button)
    click(destination)
    assert(not host.exists(picker.prefix .. "0"))
    return nil
  end
end

local function lost_registration()
  open(address)
  local second = address.prefix .. "1"
  local y = host.bounds(second, "y")
  host.release(contact)
  host.reserve(contact)
  local replacement = host.control(contact)
  host.tick(20)
  assert(host.modal() and host.diagnostic() ~= "" and host.bounds(second, "y") == y)
  host.dismiss()
  host.tick(3880)
  assert(host.diagnostic() == "" and host.bounds(second, "y") == y and host.control(contact) == replacement)
  return nil
end

local function maximum()
  open(file)
  host.tick(500)
  local last = file.prefix .. "255"
  assert(not host.modal() and host.caption(last) == "F255")
  assert(host.bounds(last, "y") == 683 - 17 * 255 and not host.exists(file.prefix .. "256"))
  return nil
end

return {
  contacts = contacts, files = files, maximum = maximum, lost_registration = lost_registration,
  empty_contacts = empty(address, "No contacts"), translated_empty_contacts = empty(address, "Aucun contact é"),
  empty_files = empty(file, "No files"), translated_empty_files = empty(file, "Aucun fichier é"),
  bad_contacts = bad_rows(address), bad_files = bad_rows(file),
  bad_contact = choose(address, "Kept"), translated_contact = choose(address, "value é", "value é"),
  bad_file = choose(file, "File: None attached"), translated_file = choose(file, "File: A", "A"),
  missing_file = changed(1), changed_file = changed(3),
  reply_contact = reply(address, "hud_hardware"), reply_file = reply(file, "worldmap_smallmap")
}
