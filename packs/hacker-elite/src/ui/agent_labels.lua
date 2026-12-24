-- SPDX-License-Identifier: GPL-3.0-or-later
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

local function rating(kind, index)
  local name = assert(ratings[kind][index + 1], "Unknown saved rating")
  return "hacker-elite:desktop.status.rating." .. kind .. "." .. name
end

local function award(index)
  return "hacker-elite:obituary.award." .. awards[index + 1]
end

return { rating = rating, award = award, awardCount = #awards }
