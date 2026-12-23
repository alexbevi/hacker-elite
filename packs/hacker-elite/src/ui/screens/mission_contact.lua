-- SPDX-License-Identifier: GPL-3.0-or-later
local ui = "hacker-elite:remote.contact."
local choices = {"money-reason", "target", "security", "more-money", "half-upfront",
  "all-upfront", "agree", "refuse"}
local rows = 14

local function open()
  return "chat"
end

local function handle(state, action, running, outcome)
  if outcome == "agreed" or outcome == "refused" then
    host.command("board", "")
    return state
  end
  for _, question in ipairs(choices) do
    if action == question then
      host.command("ask", question)
      return state
    end
  end
  return ""
end

local function row(index)
  return "contact_text " .. index
end

local function label(question, restricted)
  return ui .. "choice." .. (restricted and "criminal-refusal" or question)
end

local function layout(restricted)
  host.text("contact_title", ui .. "title", "button", 20, 30, 405, 15, "", "")
  host.shape("contact_border", "frame", 20, 45, 405, 220, "", "")
  for i = 0, rows - 1 do
    host.field(row(i), 22, 50 + 15 * i, 400, 15, "line")
  end

  local tip = ui .. "choice.tooltip"
  for index, question in ipairs(choices) do
    if not restricted or question == "refuse" then
      local i = index - 1
      local x, y = 20, 300 + 20 * i
      if i >= 5 then x, y = 230, 200 + 20 * i end
      local caption = label(question, restricted)
      host.image("contact_questionb " .. i, "menuscreenoption.tif", "menuscreenoption_h.tif",
        "menuscreenoption_c.tif", x, y, 16, 16, 100, question, tip)
      host.image_label(caption)
      host.text("contact_question " .. i, caption, "link",
        x + 15, y, 185, 15, question, tip)
    end
  end
end

local function enqueue(message)
  host.enqueue(row(rows - 1), message)
end

local function say(user, message)
  host.text_arg("user", user)
  if message then host.text_arg("message", message) end
  enqueue(host.format(ui .. (message and "speaker" or "entered")))
end

local function introduce(restricted)
  enqueue(ui .. "system.channel")
  enqueue(ui .. "system.version")
  enqueue(ui .. "system.online")
  enqueue(ui .. "space")
  say(host.cell(0, "player"))
  say(ui .. "anonymous")
  enqueue(ui .. "space")
  say(ui .. "anonymous", ui .. (restricted and "criminal.first" or "greeting"))
  enqueue(ui .. (restricted and "criminal.second" or "greeting.help"))
end

local function answer(question, outcome, count, restricted)
  say(host.cell(0, "player"), label(question, restricted))
  if outcome == "unavailable" then
    say(ui .. "anonymous", ui .. "unavailable")
    return
  end
  if count > 0 then
    say(ui .. "anonymous", host.cell(1, "reply"))
    for i = 2, count do enqueue(host.cell(i, "reply")) end
  elseif outcome == "unsupported" or outcome == "denied" then
    say(ui .. "anonymous", ui .. outcome)
  end
  enqueue(ui .. "space")
end

local function advance()
  for i = 0, rows - 2 do
    local text = host.previous(row(i + 1))
    if text ~= "" then host.caption(row(i), text, "", 0) end
  end
  local line = host.next_line()
  host.caption(row(rows - 1), line, "", math.max(1, host.bytes(line) * 5))
end

local function compose(state, address, initial, count, selected, changed, eligibility, question, outcome)
  local restricted = eligibility == "criminal-refusal"
  if initial then
    layout(restricted)
    introduce(restricted)
  elseif question ~= "" then
    answer(question, outcome, count, restricted)
  else
    advance()
  end
  return "form"
end

return { open = open, handle = handle, compose = compose }
