-- SPDX-License-Identifier: GPL-3.0-or-later
local server, relay, private = "234.773.0.666", "128.185.0.8", "128.185.0.4"
local directory = "458.615.48.651"
local quick_links = {
  quick = server, ["pack-landing-menu"] = server, ["pack-landing-cross-site"] = server,
  directory = directory, ["legacy-directory"] = directory, ["cross-site-menu"] = directory,
  ["pack-landing-directory"] = directory, ["pack-landing-foreign-menu"] = directory, ["pack-landing-private-menu"] = directory,
  rejected = private, ["held-arrival"] = server,
  ["legacy-userid"] = relay, ["cross-site-userid"] = relay,
  ["rejected-routed"] = private, ["rejected-bad-form"] = private,
  ["arrival-audio"] = server, ["arrival-audio-view-failure"] = server, ["arrival-bad-audio"] = server,
}
local dialler, subtitle = "dialler.number", "publicserver_subtitle"
local links = "linksscreen_link 0"
local preload = "sounds/fixture-arrival.wav"

local function cases()
  for _, name in ipairs({"direct", "invalid", "rejected"}) do
    host.scenario(name, "en", "alternate-arrival", "", "", 12345, false)
  end
  host.scenario("directory", "en", "alternate-arrival", "arrival-directory-audio", "", 12345, false)
  host.scenario("legacy-directory", "en", "legacy-directory", "", "", 12345, false)
  host.scenario("cross-site-menu", "en", "cross-site-menu", "arrival-directory-audio", "", 12345, false)
  host.scenario("quick", "en", "alternate-arrival", "arrival-menu-audio", "", 12345, false)
  host.scenario("pack-landing-menu", "en", "pack-landing-menu", "arrival-menu-audio", "", 12345, false)
  host.scenario("pack-landing-cross-site", "en", "pack-landing-cross-site", "arrival-menu-audio", "", 12345, false)
  for _, name in ipairs({"pack-landing-directory", "pack-landing-foreign-menu", "pack-landing-private-menu"}) do
    host.scenario(name, "en", name, "arrival-directory-audio", "", 12345, false)
  end
  host.scenario("legacy-menu", "en", "legacy-menu-entry", "", "", 12345, false)
  host.scenario("gateway", "en", "", "", "", 12345, false)
  host.scenario("legacy-gateway", "en", "legacy-gateway-entry", "", "", 12345, false)
  host.scenario("menu-glyph", "en", "alternate-arrival", "arrival-menu-audio", "connect-menu-glyph", 12345, false)
  host.scenario("rejected-routed", "en", "rejected-routed", "arrival-audio", "", 12345, false)
  host.scenario("arrival-audio", "en", "arrival-audio", "", "", 12345, false)
  host.scenario("arrival-audio-view-failure", "en", "arrival-audio", "connect-public-glyph", "", 12345, false)
  host.scenario("arrival-bad-audio", "en", "arrival-bad-audio", "", "", 12345, false)
  host.scenario("rejected-bad-form", "en", "rejected-bad-form", "", "", 12345, false)
  host.scenario("public-glyph", "en", "connect-public-glyph", "", "", 12345, false)
  host.scenario("public-conflict", "en", "", "", "", 12345, false)
  host.scenario("held-arrival", "en", "held-arrival", "", "", 12345, false)
  host.scenario("invalid-arrival-operation", "en", "invalid-arrival-operation", "", "", 12345, false)
  host.scenario("legacy-userid", "en", "legacy-userid", "", "", 12345, false)
  host.scenario("cross-site-userid", "en", "cross-site-userid", "", "", 12345, false)
  host.scenario("selected-dial-form", "en", "selected-dial-form", "", "", 12345, false)
  host.scenario("rejected-dial-form", "en", "rejected-dial-form", "", "", 12345, false)
  host.scenario("selected-dial-handoff", "en", "selected-dial-handoff", "", "", 12345, false)
  host.scenario("missing-dial-handoff", "en", "missing-dial-handoff", "", "", 12345, false)
  host.scenario("selected-dial-site", "en", "selected-dial-site", "", "", 12345, false)
  for _, name in ipairs({"declined-map-dial", "invalid-map-dial"}) do
    host.scenario(name, "en", name, "", "", 12345, false)
  end
  host.scenario("unavailable-map-dial", "en", "unavailable-map-dial", "unavailable-map-site", "", 12345, false)
  host.scenario("dialler-ownership", "en", "", "", "", 12345, false)
  return nil
end

local function click(id)
  host.mouse(id, true)
  host.mouse(id, false)
end

local function plan(name)
  click("worldmap_smallmap")
  host.advance(1000)
  if name == "invalid" or name == "gateway" or name == "legacy-gateway" then return end
  click("worldmap " .. relay)
  click("worldmap_saveconnection")
  click("worldmap " .. server)
  assert(host.hop(1) == relay and host.hop(2) == server)
end

local function await_retirement(control)
  for _ = 1, 20 do
    host.tick(110)
    if not host.exists(control) then break end
  end
  assert(not host.exists(control))
end

local function check_dial_form(name)
  local missing_handoff = name == "missing-dial-handoff"
  local rejected = missing_handoff or name == "rejected-dial-form"
  if rejected then
    click("linksscreen_link " .. host.link(server))
    click("worldmap_smallmap")
    host.advance(1000)
    click("worldmap " .. server)
    assert(host.hop(1) == server, host.hop(1))
  else
    plan(name)
  end
  local previous, world, disk = host.control(links), host.record(), host.disk()
  local expanded = host.control("worldmap_largemap")
  local pending = rejected and host.control(dialler)
  click("worldmap_connect")
  if rejected then
    local diagnostic = host.diagnostic()
    local expected = missing_handoff and "Dial handoff selection failed" or "Dial form selection failed"
    assert(host.modal() and host.contains(diagnostic, expected), diagnostic)
    assert(pending ~= 0 and host.control(dialler) == pending)
    assert(expanded ~= 0 and host.control("worldmap_largemap") == expanded)
    assert(host.record() == world and host.control(links) == previous)
    host.dismiss()
    await_retirement(dialler)
    assert(host.exists("publicserver_message"))
  else
    assert(host.exists("relay.address") and not host.exists(dialler), host.diagnostic())
    assert(host.fact("connected") == 0)
    await_retirement("relay.address")
    assert(not host.exists("relay.key") and host.exists("publicserver_option0"))
    assert(host.hop(1) == relay)
  end
  assert(host.destination() == server and not host.modal() and host.disk() == disk)
  assert(host.diagnostic() == "")
  return nil
end

local function check_selected_handoff()
  local previous, disk = host.control(links), host.disk()
  click("linksscreen_link " .. host.link(server))
  local saved_link_dial = host.control(dialler)
  for _ = 1, 20 do host.tick(110) end
  assert(host.control(dialler) == saved_link_dial and host.caption(dialler) == server)
  assert(host.fact("connected") == 0 and not host.modal() and host.diagnostic() == "")

  click("worldmap_smallmap")
  host.advance(1000)
  click("worldmap " .. server)
  assert(host.hop(1) == server)
  local planned = host.record()
  click("worldmap_connect")
  assert(host.control(dialler) ~= saved_link_dial and not host.exists("worldmap_largemap"))
  await_retirement(dialler)
  assert(host.modal() and host.caption("msgbox_title") == "Dial held at arrival", host.diagnostic())
  assert(host.fact("connected") == 0 and host.record() == planned and host.control(links) == previous)
  assert(host.disk() == disk and host.diagnostic() == "")
  return nil
end

local function check_dial_site()
  local previous, world, disk = host.control(links), host.record(), host.disk()
  click("linksscreen_link " .. host.link(relay))
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "Unavailable dial site"), diagnostic)
  assert(not host.exists(dialler) and host.fact("connected") == 0 and host.record() == world)
  assert(host.control(links) == previous and host.disk() == disk)
  host.dismiss()

  click("linksscreen_link " .. host.link(server))
  assert(host.exists(dialler) and host.fact("connected") == 0, host.diagnostic())
  await_retirement(dialler)
  assert(host.destination() == server and host.fact("connected") == 1)
  assert(host.exists("publicserver_message") and not host.modal() and host.diagnostic() == "")
  assert(host.disk() == disk)
  return nil
end

local function check_dial_request(name)
  click("linksscreen_link " .. host.link(server))
  local pending = host.control(dialler)
  assert(pending ~= 0 and host.fact("connected") == 0, host.diagnostic())
  click("worldmap_smallmap")
  host.advance(1000)
  click("worldmap " .. server)
  assert(host.hop(1) == server)
  if name == "unavailable-map-dial" then
    host.plan_route(server, relay)
  end

  local expanded, previous = host.control("worldmap_largemap"), host.control(links)
  local world, disk = host.record(), host.disk()
  click("worldmap_connect")
  if name ~= "declined-map-dial" then
    assert(host.modal() and host.contains(host.diagnostic(), "Invalid dial request action"))
    host.dismiss()
  else
    assert(not host.modal() and host.diagnostic() == "")
  end
  assert(host.control("worldmap_largemap") == expanded and host.control(dialler) == pending)
  assert(host.control(links) == previous and host.record() == world and host.disk() == disk)

  await_retirement(dialler)
  assert(host.destination() == server and host.fact("connected") == 1)
  assert(host.hop(1) == server and host.hop(2) == "" and host.disk() == disk)
  return nil
end

local function finish(name)
  if quick_links[name] then
    click("linksscreen_link " .. host.link(quick_links[name]))
  else
    click("worldmap_connect")
  end
  assert(host.exists(dialler), host.diagnostic())
  assert(host.sound_events(preload) == "")
  if name == "dialler-ownership" then host.release(dialler) end
  await_retirement(dialler)
end

local function rollback(name, previous, foreign, world)
  local error = host.diagnostic()
  assert(host.modal() and error ~= "", name)
  if name == "invalid" then
    assert(host.contains(error, "Unsupported connection landing for gateway"), error)
  elseif name == "pack-landing-cross-site" then
    assert(host.contains(error, "Unsupported connection landing for public-server"), error)
  elseif name == "cross-site-menu" or name == "pack-landing-foreign-menu" or name == "pack-landing-private-menu" then
    assert(host.contains(error, "Unsupported connection landing for internic"), error)
    assert(not host.exists("menuscreentext 0 2 " .. directory))
  elseif name == "cross-site-userid" then
    assert(host.contains(error, "Unsupported connection landing for internal"), error)
    assert(not host.exists("useridscreen_name"))
  elseif name == "rejected-bad-form" then
    assert(host.contains(error, "Editable form cannot request a data source or parent"), error)
  elseif name == "invalid-arrival-operation" then
    assert(host.contains(error, "Dial arrival selection failed"), error)
  elseif name == "arrival-bad-audio" then
    assert(host.contains(error, "Invalid audio resource component"), error)
  end
  assert(host.fact("connected") == 0 and host.record() == world)
  assert(host.control(links) == previous and not host.exists("publicserver_message"))
  assert(host.exists("worldmap_smallmap") and not host.exists("publicserver_option0"))
  if foreign then assert(host.control(subtitle) == foreign) end
  host.dismiss()
  host.advance(10000)
  assert(host.diagnostic() == "" and not host.exists(dialler) and host.control(links) == previous)
end

local function run(name)
  if name == "rejected" or name == "rejected-routed" or name == "rejected-bad-form" then
    host.private_site(relay, private, name == "rejected")
  end
  host.set("speed", 1)
  host.save()
  host.reopen()
  click("okbutton 0 0 127.0.0.1")
  host.advance(1000)
  if name == "selected-dial-handoff" then return check_selected_handoff() end
  if name == "selected-dial-site" then return check_dial_site() end
  if name == "declined-map-dial" or name == "invalid-map-dial" or name == "unavailable-map-dial" then
    return check_dial_request(name)
  end
  if name == "selected-dial-form" or name == "rejected-dial-form" or name == "missing-dial-handoff" then
    return check_dial_form(name)
  end
  if not quick_links[name] then plan(name) end
  local previous, world, disk = host.control(links), host.record(), host.disk()
  local foreign
  if name == "public-conflict" then
    host.reserve(subtitle)
    foreign = host.control(subtitle)
  end
  finish(name)
  local userid_sound = name == "legacy-userid" or name == "cross-site-userid"
  local sounds = host.sound_events(userid_sound and "sounds/login.wav" or preload)
  local should_preload = name == "legacy-userid" or name == "arrival-audio" or name == "quick"
    or name == "pack-landing-menu" or name == "directory" or name == "pack-landing-directory"
  assert(sounds == (should_preload and "cache" or ""), sounds)
  if name == "held-arrival" then
    assert(host.modal() and host.caption("msgbox_title") == "Route held")
    assert(host.fact("connected") == 0 and host.record() == world and host.control(links) == previous)
    host.dismiss()
    host.tick(5000)
    assert(not host.modal() and not host.exists(dialler) and host.fact("connected") == 0)
  elseif name == "arrival-audio" then
    assert(host.destination() == server and host.exists("publicserver_message") and not host.modal())
    host.tick(2000)
    assert(host.sound_events(preload) == "")
  elseif name == "direct" or name == "quick" or name == "legacy-menu" or name == "pack-landing-menu" then
    assert(host.destination() == server and host.exists("publicserver_option0"), host.diagnostic())
    assert(not host.exists("publicserver_message") and not host.exists("worldmap_largemap"))
    assert(host.hop(1) == (quick_links[name] and server or relay))
  elseif name == "gateway" or name == "legacy-gateway" then
    assert(host.destination() == "" and host.hop(0) == "127.0.0.1" and host.hop(1) == "")
    assert(host.fact("connected") == 0)
    assert(host.exists(links) and host.control(links) ~= previous and not host.modal())
  elseif name == "legacy-userid" then
    assert(host.destination() == relay and host.exists("useridscreen_name") and host.principal() == "", host.diagnostic())
  elseif name == "directory" or name == "legacy-directory" or name == "pack-landing-directory" then
    assert(host.destination() == directory and host.exists("menuscreentext 0 2 " .. directory), host.diagnostic())
    assert(not host.exists("messagescreen_message") and host.principal() == "" and not host.has_identity())
  elseif name == "rejected" then
    assert(host.fact("connected") == 0 and host.exists("messagescreen_click 0 127.0.0.1"), host.diagnostic())
    assert(not host.modal() and not host.exists("publicserver_option0"))
  elseif name == "rejected-routed" then
    assert(host.caption("dialogscreen_subtitle") == "Log on complete", host.diagnostic())
    assert(host.fact("connected") == 0 and host.hop(0) == "127.0.0.1" and host.hop(1) == "")
    assert(host.principal() == "" and not host.has_security() and not host.modal())
    click("okbutton 0 0 127.0.0.1")
    assert(host.exists(links))
  else
    rollback(name, previous, foreign, world)
  end
  assert(host.disk() == disk and host.diagnostic() == "")
  return nil
end

return {cases = cases, run = run}
