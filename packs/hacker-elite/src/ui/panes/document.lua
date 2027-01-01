-- SPDX-License-Identifier: GPL-3.0-or-later

local function reply(subject_key, body_key, argument, value)
  local subject = host.format(subject_key)
  host.string_arg(argument, value)
  host.reply_text(subject, host.format(body_key))
  return "reply"
end

local function new(prefix, key, header_style)
  local function button(label, action, x, y, width)
    host.text(prefix .. label, key .. label, "button", x, y, width, 15, action, key .. label .. ".tooltip")
  end

  local function frame()
    host.close_sound("close.wav", 25)
    host.poll(2, false)
    host.shape("localint_background", "panel", 725, 187, 296, 534, "", "")
    button("title", "close", 728, 190, 289)
  end

  local function header(id, text, y, height, duration)
    host.text(prefix .. id, text, header_style, 728, y, 289, height, "", "")
    host.reveal(duration or 100)
  end

  local function links(text, count, argument)
    local parts = { text }
    if count > 0 then
      parts[#parts + 1] = host.message_text(key .. "links.heading")
      for i = 1, count do
        host.string_arg(argument, host.value(i, "link", 0))
        parts[#parts + 1] = host.message_text(host.format(key .. "link"))
      end
    end
    return parts
  end

  local function body(id, text, y)
    local height = 698 - y
    host.document(prefix .. id, 728, y, 289, height, key .. "scroll.up", key .. "scroll.track", key .. "scroll.down")
    local count = host.wrap(text) + 2
    if not host.measured_lines() and (host.bytes(text) <= 4 or count <= 3) then count = 15 end
    host.scroll_range(count, math.max(1, height // host.line_pitch()))
  end

  local function footer(action)
    button("close", "close", 728, 703, 95)
    button("reply", "reply", 825, 703, 95)
    button(action, action, 922, 703, 95)
  end

  return { frame = frame, header = header, links = links, body = body, footer = footer }
end

return { new = new, reply = reply }
