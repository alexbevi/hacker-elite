-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:desktop.mail."
local document = (...).document
local pane = document.new("email_", key, "clipped-row")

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
  host.named_fields()
  host.compose_reply()
  return "reading"
end

local function compose(_, phase)
  if phase == "reply" then
    host.reply_prefill("source", "none")
    return document.reply(key .. "reply.subject", key .. "reply.body", "value", host.field_text("subject"))
  end

  local subject = host.field_text("subject")
  local links = host.number(0, "links")
  local codes = host.number(0, "codes")
  pane.frame()
  pane.header("from", format("sender", host.field_text("from")), 210, 30)
  host.text_arg("value", host.date(host.number(0, "date"), "hacker-elite:calendar.short"))
  pane.header("date", host.format(key .. "date"), 245, 15)
  pane.header("subject", format("subject", subject), 265, 30)
  local content = body(host.field_text("body"), links, codes, host.field_text("attachment"))
  pane.body("body", content, 300)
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
