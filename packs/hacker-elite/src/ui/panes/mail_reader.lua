-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:desktop.mail."
local pane = (...).document.new("email_", key, "clipped-row")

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
  local parts = pane.links(text, links, "value")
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

local function open()
  return "reading"
end

local function compose(_, _, _, _, _, _, sender, subject, text, attachment, links, codes)
  pane.frame()
  host.reply_template(key .. "reply.subject", key .. "reply.body", "value", subject)
  pane.header("from", format("sender", sender), 210, 30)
  host.text_arg("value", host.date(host.number(0, "date"), "hacker-elite:calendar.short"))
  pane.header("date", host.format(key .. "date"), 245, 15)
  pane.header("subject", format("subject", subject), 265, 30)
  pane.body("body", body(text, links, codes, attachment), 300)
  pane.footer("delete")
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
