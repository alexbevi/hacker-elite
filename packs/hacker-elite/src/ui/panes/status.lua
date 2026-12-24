-- SPDX-License-Identifier: GPL-3.0-or-later
local labels = (...).agent_labels
local key = "hacker-elite:desktop.status."

local function heading(id, title, y)
  host.text(id, key .. title, "mini-title", 778, y, 246, 20, "", "")
  host.hit_box(778, y, 80, 20)
end

local function rating(kind, y)
  local index = host.number(0, kind)
  if kind == "uplink" then host.integer_arg("grade", 17 - index) end
  host.text_arg("rating", labels.rating(kind, index))
  host.text("status_" .. kind .. "rating", host.format(key .. kind), "local-text", 728, y, 291, 30, "", "")
  host.reveal_rate(50)
end

local function awards()
  local count = 0
  for id = 0, labels.awardCount - 1 do
    if host.completed(id) then
      if count == 0 then
        host.text("status_completed", key .. "heading.completed", "mini-title", 733, 478, 280, 20, "", "")
      end
      local x, y = 733 + (count % 2) * 140, 503 + (count // 2) * 18
      host.text("status_completed " .. id, labels.award(id), "clipped-text", x, y, 140, 18, "", "")
      count = count + 1
    end
  end
end

local function compose()
  host.close_sound("close.wav", 25)
  host.shape("localint_background", "panel", 725, 187, 296, 480, "", "")
  host.text("status_title", key .. "title", "button", 728, 190, 289, 15, "close", key .. "close.tooltip")
  heading("status_ratingstitle", "heading.ratings", 227)
  rating("uplink", 257)
  rating("neuromancer", 307)
  heading("status_legaltitle", "heading.criminal", 377)
  host.text("status_legal", key .. "none", "local-text", 733, 407, 281, 60, "", "")
  host.reveal_rate(50)
  awards()
  return "form"
end

local function open()
  return "snapshot"
end

local function handle(state, action)
  if action ~= "close" then return "" end
  host.command("close", "")
  return state
end

return { open = open, compose = compose, handle = handle }
