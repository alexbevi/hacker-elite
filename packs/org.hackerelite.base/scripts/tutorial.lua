-- SPDX-License-Identifier: GPL-3.0-or-later
-- Chapter 1 policy. Narrative provenance and native branches: docs/evidence/tutorial-progression.md.
local prefix = "org.hackerelite.base:tutorial."
local lessons = {
    {"desktop.welcome", true, false},
    {"desktop.move", true, false},
    {"desktop.hardware.open", false},
    {"desktop.hardware.gateway", true, false},
    {"desktop.hardware.location", nil, false},
    {"desktop.hardware.upgrades", nil, false},
    {"desktop.memory.open", false},
    {"desktop.memory.contents", true, false},
    {"desktop.status.open", false},
    {"desktop.status.ratings", true, false},
    {"desktop.status.work", nil, false},
    {"desktop.finance.open", false},
    {"desktop.finance.balance", true, false},
    {"desktop.mail.compose", nil, false},
    {"desktop.software.run", nil, false},
    {"desktop.location", nil, false},
    {"desktop.clock.speed", nil, false},
    {"desktop.cpu.tasks", nil, false},
    {"desktop.map.open", false},
    {"desktop.map.connections", true, false},
    {"desktop.map.close", false},
    {"desktop.mail.open", nil, false},
    {"desktop.mail.welcome", true, false},
    {"desktop.missions.queue", true, false},
    {"desktop.mission.open", false},
    {"desktop.mission.details", true, false},
    {"desktop.mission.close", false},
    {"desktop.complete", true, false},
}
local lesson_hints = {
    [1]={"tutorial-body"}, [3]={"hardware"}, [7]={"memory"}, [9]={"status"}, [12]={"finance"},
    [14]={"compose"}, [15]={"software"}, [16]={"date", "location"},
    [17]={"pause", "normal-speed", "fast-speed", "fastest-speed"}, [18]={"first-task-priority"},
    [19]={"open-map"}, [21]={"close-map"}, [25]={"first-mission"}, [27]={"close-mission"},
    [28]={"tutorial-body"},
}
local pane_objectives = {[3]="hardware", [7]="memory", [9]="status", [12]="finance", [25]="mission", [27]="none"}
local function encode(step, allowed, latch)
    return step | (allowed and 256 or 0) | (latch and 512 or 0)
end
local function suspend(latch)
    host.suspend()
    return encode(0, false, latch)
end
local function enter(step, allowed, latch, mail, mission)
    if step == 29 then return suspend(latch) end
    if step == 23 and mail == "" then step = 24 end
    if step == 25 and mission ~= "org.hackerelite.base:session.owner.uplink" then step = 28 end
    local lesson = lessons[step]
    if lesson[2] ~= nil then allowed = lesson[2] end
    if lesson[3] ~= nil then latch = lesson[3] end
    local narrative = prefix .. lesson[1] .. ".prompt"
    if step == 22 and mail ~= "org.hackerelite.base:session.mail.welcome.subject" then
        allowed = true
        narrative = prefix .. "desktop.mail.none.prompt"
    end
    host.lesson(prefix .. lesson[1], narrative, allowed)
    for _, target in ipairs(lesson_hints[step] or {}) do host.hint(target) end
    if step == 22 and mail == "org.hackerelite.base:session.mail.welcome.subject" then
        host.hint("first-mail")
    end
    return encode(step, allowed, latch)
end
local function advance(state, event, pane, map, mail, mission)
    local step, allowed, latch = state & 255, state & 256 ~= 0, state & 512 ~= 0
    if event == "start" or event == "recreate" or event == "select-desktop" then
        return enter(1, false, false, mail, mission)
    end
    if event == "skip" then return suspend(latch) end
    if step == 0 then return state end
    if event == "continue" then return encode(step, allowed, latch or allowed) end
    if event ~= "tick" then error("Unknown tutorial event") end
    local complete
    if pane_objectives[step] then complete = pane == pane_objectives[step]
    elseif step == 19 then complete = map == "expanded"
    elseif step == 21 then complete = map == "compact"
    elseif step == 22 then complete = pane == "mail" or latch
    else complete = latch end
    if complete then return enter(step + 1, allowed, latch, mail, mission) end
    return state
end
return {advance=advance}
