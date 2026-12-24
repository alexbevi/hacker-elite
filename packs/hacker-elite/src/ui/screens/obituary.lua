-- SPDX-License-Identifier: GPL-3.0-or-later
local terminal = (...).terminal
local prefix = "hacker-elite:obituary."
local labels = (...).agent_labels

local function rating(kind)
  return labels.rating(kind, host.number(0, kind))
end

local function formatted_number(key, field, argument)
  host.integer_arg(argument or key, host.number(0, field or key))
  return host.format(prefix .. key)
end

local function label(id, text, style, x, y, width, height)
  host.text("obituary_" .. id, text, style, x, y, width, height, "inspect", "")
end

local function statistic(id, title, value, y)
  label(id .. "text", prefix .. title, "inset-medium", 20, y, 140, 15)
  label(id, value, "wrapped-link", 190, y, 100, 15)
end

local function statistics(agent)
  host.string_arg("agent", agent)
  label("name", host.format(prefix .. "agent"), "inset-large", 20, 200, 200, 40)
  label("text", host.cell(0, "reason"), "wrapped-link", 20, 240, 400, 50)
  statistic("finances", "finances", formatted_number("credits", "money"), 300)
  statistic("urating", "uplink", rating("uplink"), 320)
  statistic("nrating", "neuromancer", rating("neuromancer"), 340)
  local function count(id, field, y)
    label(id, formatted_number(field, field, "count"), "wrapped-link", 350, y, 300, 15)
  end
  count("highsecurityhacks", "high_security", 300)
  count("systemsdestroyed", "systems", 320)
  count("livesruined", "lives", 340)
  label("score", formatted_number("score"), "inset-large", 360, 410, 200, 25)
end

local function special_missions()
  local mask, completed = host.number(0, "special_missions"), 0
  for bit = 0, labels.awardCount - 1 do
    if mask & (1 << bit) ~= 0 then
      terminal.picture("obituary_award " .. bit, "awards/award" .. bit, 30 + completed * 18, 420, 16, 16, "inspect")
      host.text_arg("mission", labels.award(bit))
      host.tooltip(host.format(prefix .. "award.tooltip"))
      completed = completed + 1
    end
  end
  label("specialmissions", prefix .. "awards", "inset-medium", 20, 400, 120, 15)
  host.integer_arg("completed", completed)
  host.integer_arg("total", 12)
  label("numberoutof", host.format(prefix .. "awards.count"), "wrapped-link", 190, 400, 120, 15)
end

local function compose(_, _, _, _, _, _, agent)
  terminal.logo()
  statistics(agent)
  special_missions()
  terminal.return_button("obituary_mainmenu")
  terminal.picture("pi", "mainmenu/pi", 5, 5, 16, 16, "makers", prefix .. "makers.tooltip")
  return "form"
end

local function open()
  return "frozen"
end

local function handle(state, action)
  if action == "return" then host.command("open", "login")
  elseif action == "makers" then host.command("open", "credits")
  else return "" end
  return state
end

return { open = open, compose = compose, handle = handle }
