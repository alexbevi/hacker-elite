-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:desktop.mail."

local function format(label, value)
  host.string_arg("value", value)
  return host.format(key .. label)
end

local function line(label, value)
  return host.message_text(format(label, value))
end

local function address_before(left, right)
  local a, b = left.address, right.address
  for i = 1, math.min(#a, #b) do
    local x, y = string.byte(a, i), string.byte(b, i)
    if x ~= y then return x < y end
  end
  if #a ~= #b then return #a < #b end
  return left.index < right.index
end

local function body(text, links, codes, attachment)
  local parts = { text }
  if links > 0 then
    parts[#parts + 1] = host.message_text(key .. "links.heading")
    for i = 1, links do
      parts[#parts + 1] = line("link", host.value(i, "link", 0))
    end
  end
  if codes > 0 then
    parts[#parts + 1] = host.message_text(key .. "codes.heading")
    local ordered = {}
    for i = 1, codes do
      ordered[i] = { index = i, address = host.value(i, "address", 0) }
    end
    table.sort(ordered, address_before)
    for _, code in ipairs(ordered) do
      parts[#parts + 1] = line("code.host", host.value(code.index, "host", 0))
      parts[#parts + 1] = line("code.value", host.value(code.index, "code", 0))
    end
  end
  if attachment ~= "" then parts[#parts + 1] = line("attachment", attachment) end
  return format("body", table.concat(parts))
end

local function button(label, action, x, y, width)
  host.text("email_" .. label, key .. label, "button", x, y, width, 15, action, key .. label .. ".tooltip")
end

local function header(id, text, y, height)
  host.text("email_" .. id, text, "clipped-row", 728, y, 289, height, "", "")
  host.reveal(100)
end

local function document(text)
  local height = 398
  host.document("email_body", 728, 300, 289, height, key .. "scroll.up", key .. "scroll.track", key .. "scroll.down")
  local count = host.wrap(text) + 2
  if not host.measured_lines() and (host.bytes(text) <= 4 or count <= 3) then count = 15 end
  host.scroll_range(count, math.max(1, height // host.line_pitch()))
end

local function open()
  return "reading"
end

local function compose(_, _, _, _, _, _, sender, subject, text, attachment, links, codes)
  host.close_sound("close.wav", 25)
  host.poll(2, false)
  host.reply_template(key .. "reply.subject", key .. "reply.body", "value", subject)
  host.shape("localint_background", "panel", 725, 187, 296, 534, "", "")
  button("title", "close", 728, 190, 289)
  header("from", format("sender", sender), 210, 30)
  host.text_arg("value", host.date(host.number(0, "date"), "hacker-elite:calendar.short"))
  header("date", host.format(key .. "date"), 245, 15)
  header("subject", format("subject", subject), 265, 30)
  document(body(text, links, codes, attachment))
  button("close", "close", 728, 703, 95)
  button("reply", "reply", 825, 703, 95)
  button("delete", "delete", 922, 703, 95)
  return "form"
end

local function handle(state, action, current, known_sender)
  if action == "close" or not current then
    host.command("close", "")
  elseif action == "reply" then
    host.command(known_sender and "reply" or "missing-sender", "")
  elseif action == "delete" then
    host.command("delete", "")
  else
    return ""
  end
  return state
end

return { open = open, compose = compose, handle = handle }
