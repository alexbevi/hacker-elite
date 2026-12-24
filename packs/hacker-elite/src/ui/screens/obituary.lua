-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:obituary."
local ratings = {
  uplink = {
    "unregistered", "registered", "beginner", "novice", "confident", "intermediate",
    "skilled", "experienced", "knowledgeable", "uber_skilled", "professional", "elite",
    "mage", "expert", "veteran", "techno_mage", "terminal",
  },
  neuromancer = {
    "morally_bankrupt", "sociopathic", "indiscriminate", "notorious", "untrustworthy",
    "neutral", "aggressive", "single_minded", "activist", "anarchic", "revolutionary",
  },
}
local awards = {
  "backfire", "tracer", "take_me_to_your_leader", "arc_infiltration", "counter_attack",
  "maiden_flight", "darwin", "save_it_for_the_jury", "shiny_hammer", "grand_tour",
  "mole", "wargames", "reserved12", "reserved13", "reserved14", "reserved15",
}

local function rating(kind)
  local name = assert(ratings[kind][host.number(0, kind) + 1], "Unknown saved rating")
  return "hacker-elite:desktop.status.rating." .. kind .. "." .. name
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

local function picture(id, path, x, y, width, height, action, tip)
  local normal = path .. ".tif"
  local button = action and action ~= "inspect"
  local hover = button and path .. "_h.tif" or normal
  local pressed = button and path .. "_c.tif" or normal
  host.image(id, normal, hover, pressed, x, y, width, height, 85, action or "", tip or "")
  host.fit_image()
  host.blend_image()
end

local function special_missions()
  local mask, completed = host.number(0, "special_missions"), 0
  for index, title in ipairs(awards) do
    local bit = index - 1
    if mask & (1 << bit) ~= 0 then
      picture("obituary_award " .. bit, "awards/award" .. bit, 30 + completed * 18, 420, 16, 16, "inspect")
      host.text_arg("mission", prefix .. "award." .. title)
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
  picture("mainmenu_background", "mainmenu/uplinklogo", 342, 75, 425, 60)
  statistics(agent)
  special_missions()
  picture("obituary_mainmenu", "mainmenu/exitgame", 984, 728, 32, 32, "return", prefix .. "return.tooltip")
  picture("pi", "mainmenu/pi", 5, 5, 16, 16, "makers", prefix .. "makers.tooltip")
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
