-- SPDX-License-Identifier: GPL-3.0-or-later
local pane = (...).inspection
local labels = (...).agent_labels
local key = "hacker-elite:desktop.status."

local function rating(kind, y)
  local index = host.number(0, kind)
  if kind == "uplink" then host.integer_arg("grade", 17 - index) end
  host.text_arg("rating", labels.rating(kind, index))
  pane.caption("status_" .. kind .. "rating", host.format(key .. kind), 728, y, 291, 30)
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
  pane.frame("status_title", key)
  pane.heading("status_ratingstitle", key .. "heading.ratings", 778, 227)
  rating("uplink", 257)
  rating("neuromancer", 307)
  pane.heading("status_legaltitle", key .. "heading.criminal", 778, 377)
  pane.caption("status_legal", key .. "none", 733, 407, 281, 60)
  awards()
  return "form"
end

return { open = pane.open, compose = compose, handle = pane.handle }
