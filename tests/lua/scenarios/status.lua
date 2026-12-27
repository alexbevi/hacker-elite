-- SPDX-License-Identifier: GPL-3.0-or-later
local title, uplink, neuro = "status_title", "status_uplinkrating", "status_neuromancerrating"

local function click(id)
  host.mouse(id, false)
end

local function entry()
  assert(host.exists(title) and host.exists("linksscreen_link 0") and host.exists("worldmap_smallmap"))
  assert(not host.modal() and not host.exists("status_completed"))
  assert(host.bounds(uplink, "x") == 728 and host.bounds(uplink, "y") == 257)
  assert(host.bounds(uplink, "w") == 291 and host.bounds(uplink, "h") == 30)
  assert(host.bounds("status_legal", "y") == 407 and host.bounds("status_legaltitle", "w") == 80)
  assert(host.caption(uplink) == "" and host.caption(neuro) == "")
  host.tick(49)
  assert(host.caption(uplink) == "")
  host.tick(1)
  assert(host.caption(uplink) == "")
  host.tick(1)
  assert(host.caption(uplink) == "G")
  host.tick(149)
  assert(host.caption("status_legal") == "None")
  host.advance(4800)
  assert(host.caption(uplink) == "GRADE 16 UPLINK AGENT\nRating: Registered")
  assert(host.caption(neuro) == "NEUROMANCER (Unofficial)\nRating: Neutral")
  return nil
end

local function awards()
  assert(host.caption("status_completed") == "Completed missions")
  assert(host.caption("status_completed 1") == "Tracer")
  assert(host.caption("status_completed 5") == "MaidenFlight")
  assert(host.caption("status_completed 10") == "Mole????")
  assert(host.caption("status_completed 15") == "15")
  assert(not host.exists("status_completed 0") and not host.exists("status_completed 16"))
  for slot, id in ipairs({1, 5, 10, 15}) do
    local label = "status_completed " .. id
    assert(host.bounds(label, "x") == (slot % 2 == 1 and 733 or 873))
    assert(host.bounds(label, "y") == (slot <= 2 and 503 or 521))
  end
end

local function reopen()
  local remote = host.control("linksscreen_link 0")
  local original = host.control(title)
  host.tick(999)
  assert(host.caption(uplink) == "GRADE 16 UPLINK AGENT\nRating: Registered")
  assert(not host.exists("status_completed"))
  host.stale_click(title)
  host.tick(0)
  assert(host.control(title) == original and host.silent())
  click(title)
  assert(not host.exists(title) and host.sounds("sounds/close.wav", 25) == 1)
  assert(host.control("linksscreen_link 0") == remote)
  click("hud_status")
  host.advance(5000)
  assert(host.caption(uplink) == "GRADE 1 UPLINK AGENT\nRating: TERMINAL")
  assert(host.caption(neuro) == "NEUROMANCER (Unofficial)\nRating: Revolutionary")
  awards()
  host.activate_retired(original)
  host.tick(0)
  assert(host.exists(title) and host.silent())
  click("hud_finance")
  assert(not host.exists(title) and host.exists("finance_title"))
  click("hud_status")
  assert(not host.exists("finance_title") and host.exists(title))
  click("worldmap_smallmap")
  assert(not host.exists(title) and host.exists("worldmap_largemap"))
  click("hud_status")
  assert(host.exists(title) and host.exists("worldmap_largemap"))
  click("hud_status")
  assert(not host.exists(title) and not host.exists("status_completed 1") and host.exists("worldmap_largemap"))
  return nil
end

local function ratings()
  local ranks = {
    "Unregistered", "Registered", "Beginner", "Novice", "Confident", "Intermediate", "Skilled",
    "Experienced", "Knowledgeable", "Uber-Skilled", "Professional", "Elite", "Mage", "Expert",
    "Veteren", "Techno-mage", "TERMINAL",
  }
  local reputation = {
    "Morally bankrupt", "Sociopathic", "Indiscriminate", "Notorious", "Untrustworthy",
    "Neutral", "Aggressive", "Single minded", "Activist", "Anarchic", "Revolutionary",
  }
  for i, rank in ipairs(ranks) do
    local n = i <= #reputation and i or #reputation
    click(title)
    host.ratings(i - 1, n - 1)
    click("hud_status")
    host.advance(5000)
    assert(host.caption(uplink) == "GRADE " .. (18 - i) .. " UPLINK AGENT\nRating: " .. rank)
    assert(host.caption(neuro) == "NEUROMANCER (Unofficial)\nRating: " .. reputation[n])
  end
  click(title)
  assert(not host.exists(title) and not host.exists(uplink))
  return nil
end

local function replacement()
  assert(not host.exists(title) and host.caption("inspect") == "None")
  click("inspect")
  assert(host.exists("dismiss") and host.silent())
  click("dismiss")
  assert(not host.exists("inspect") and host.sounds("sounds/close.wav", 40) == 1)
  click("hud_status")
  click("hud_status")
  assert(not host.exists("dismiss") and host.sounds("sounds/close.wav", 40) == 1)
  return nil
end

local function reload_manifest(name)
  host.manifest(name)
  host.key("F5", false)
end

local function reload()
  local remote = host.control("linksscreen_link 0")
  local original = host.control(title)
  local toolbar = host.control("hud_status")
  host.key("Ctrl+Alt+F5", false)
  assert(not host.modal() and host.control("hud_status") ~= toolbar)
  assert(host.control(title) == original and host.control("linksscreen_link 0") == remote)
  host.ratings(2, 10)

  reload_manifest("invalid")
  assert(host.modal() and host.contains(host.diagnostic(), "Rejected layout"))
  assert(host.control(title) == original and not host.exists("partial"))
  assert(host.control("linksscreen_link 0") == remote and host.silent())
  host.dismiss()

  host.mouse(title, true)
  reload_manifest("replacement")
  assert(host.diagnostic() == "" and not host.exists(title))
  assert(host.caption("inspect") == "None" and host.exists("dismiss"))
  host.mouse("dismiss", false)
  host.activate_retired(original)
  assert(host.exists("dismiss") and host.control("linksscreen_link 0") == remote and host.silent())

  reload_manifest("original")
  host.tick(5000)
  assert(host.caption(uplink) == "GRADE 16 UPLINK AGENT\nRating: Registered")
  assert(host.caption(neuro) == "NEUROMANCER (Unofficial)\nRating: Neutral")
  awards()

  reload_manifest("replacement")
  click("dismiss")
  assert(not host.exists("dismiss") and host.sounds("sounds/close.wav", 40) == 1)
  assert(host.control("linksscreen_link 0") == remote)
  host.ratings(3, 10)
  click("hud_status")
  assert(host.exists("dismiss") and not host.exists(title))
  click("dismiss")
  assert(host.sounds("sounds/close.wav", 40) == 1)

  click("worldmap_smallmap")
  click("hud_status")
  local map = host.control("worldmap_largemap")
  host.sounds("sounds/close.wav", -1)
  reload_manifest("original")
  host.tick(5000)
  assert(host.control("worldmap_largemap") == map and host.exists(title) and host.silent())
  assert(host.caption(uplink) == "GRADE 14 UPLINK AGENT\nRating: Novice")
  click(title)
  assert(not host.exists(title) and host.control("worldmap_largemap") == map)
  assert(host.sounds("sounds/close.wav", 25) == 1)
  return nil
end

return { entry = entry, reopen = reopen, ratings = ratings, replacement = replacement, reload = reload }
