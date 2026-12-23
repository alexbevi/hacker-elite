-- SPDX-License-Identifier: GPL-3.0-or-later
-- Native chapter policy and narrative provenance: docs/evidence/tutorial-chapter-two.md and tutorial-chapter-three.md.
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
local function encode(step, allowed, latch, chapter)
    return step | (allowed and 256 or 0) | (latch and 512 or 0) | ((chapter or 1) << 10)
end
local function suspend(latch)
    host.debug("tutorial", 2, "candidate tutorial suspended")
    host.suspend()
    return encode(0, false, latch, 0)
end
local function enter(step, allowed, latch, mail, mission)
    if step == 29 then return suspend(latch) end
    if step == 23 and mail == "" then step = 24 end
    if step == 25 and mission ~= "org.hackerelite.base:session.owner.uplink" then step = 28 end
    local lesson = lessons[step]
    if lesson[2] ~= nil then allowed = lesson[2] end
    if lesson[3] ~= nil then latch = lesson[3] end
    local narrative = prefix .. lesson[1] .. ".prompt"
    if step == 22 and mail ~= "org.hackerelite.base:session.mail.welcome.from" then
        allowed = true
        narrative = prefix .. "desktop.mail.none.prompt"
    end
    host.debug("tutorial", 2, "candidate lesson=" .. prefix .. lesson[1])
    host.lesson(prefix .. lesson[1], narrative, allowed)
    for _, target in ipairs(lesson_hints[step] or {}) do host.hint(target) end
    if step == 22 and mail == "org.hackerelite.base:session.mail.welcome.from" then
        host.hint("first-mail")
    end
    return encode(step, allowed, latch)
end
local hack_lessons = {
    {"hack.welcome", true, false},
    {"hack.mission.open", false, false},
    {"hack.mission.aim", true, false},
    {"hack.connection.disconnect", false, false},
    {"hack.connection.test", false, false},
    {"hack.connection.verify", true, false},
    {"hack.connection.opening", false, false},
    {"hack.authentication.user-id", true, false},
    {"hack.authentication.hack", true, false},
    {"hack.software.disconnect", false, false},
    {"hack.software.internal", nil, nil},
    {"hack.internal.credentials", true, false},
    {"hack.internal.login", false, false},
    {"hack.internal.accepted", true, false},
    {"hack.internal.services", nil, false},
    {"hack.internal.work", nil, false},
    {"hack.software.upgrades", false, false},
    {"hack.software.sales", true, false},
    {"hack.software.password", true, false},
    {"hack.software.buy-password", false, false},
    {"hack.software.password-installed", true, false},
    {"hack.connection.return", false, false},
    {"hack.software.run-menu", true, false},
    {"hack.software.open-menu", false, false},
    {"hack.software.launch-password", nil, nil},
    {"hack.software.password-running", true, false},
    {"hack.password.target", false, nil},
    {"hack.trace.disconnected", true, false},
    {"hack.trace.detected", true, false},
    {"hack.trace.test-exception", true, false},
    {"hack.hack.prepare", true, false},
    {"hack.trace.warning", true, false},
    {"hack.trace.shop", false, nil},
    {"hack.trace.select", true, false},
    {"hack.trace.versions", true, false},
    {"hack.trace.buy", false, nil},
    {"hack.trace.launch", false, false},
    {"hack.trace.running", true, false},
    {"hack.route.prepare", true, false},
    {"hack.route.bounce", true, false},
    {"hack.route.disconnect", false, nil},
    {"hack.route.map", false, nil},
    {"hack.route.explain", true, false},
    {"hack.route.internic", false, nil},
    {"hack.route.public", false, nil},
    {"hack.route.internal", false, nil},
    {"hack.route.target", false, nil},
    {"hack.route.ready", true, false},
    {"hack.route.connect", false, nil},
    {"hack.connection.bypass", nil, nil},
    {"hack.password.start", false, nil},
    {"hack.password.target-again", nil, nil},
    {"hack.authentication.success", true, false},
    {"hack.files.open", false, nil},
    {"hack.files.objective", true, false},
    {"hack.files.copier-start", false, nil},
    {"hack.files.target", nil, nil},
    {"hack.files.copying", nil, nil},
    {"hack.files.memory", nil, nil},
    {"hack.files.pickup", nil, nil},
    {"hack.files.store", nil, nil},
    {"hack.connection.leave", nil, nil},
    {"hack.logs.cleanup", true, false},
    {"hack.logs.records", true, false},
    {"hack.logs.traces", nil, false},
    {"hack.mission.reopen", false, nil},
    {"hack.mission.reply", nil, nil},
    {"hack.mission.attach", nil, nil},
    {"hack.mission.send", nil, nil},
    {"hack.mission.complete", true, false},
    {"hack.mission.payment", nil, false},
    {"hack.mission.rating", nil, false},
    {"hack.mission.future", nil, false},
    {"hack.complete", nil, false},
}
local hack_hints = {
    [2]={"first-mission"}, [4]={"disconnect"}, [7]={"welcome-continue"}, [10]={"disconnect"},
    [24]={"software"}, [37]={"software"}, [41]={"disconnect"}, [42]={"open-map"},
    [58]={"third-task-increase"}, [59]={"memory"}, [66]={"first-mission"},
    [67]={"mission-reply"}, [68]={"attach-file"}, [69]={"send-mail"},
}
local function enter_hack(step, allowed, latch)
    if step == 75 then return suspend(latch) end
    if step == 4 and not host.is_connected() then return encode(step, allowed, latch, 2) end
    if step >= 46 and step <= 48 and host.route_count() == 1 then
        return enter_hack(43, allowed, latch)
    end
    if step == 6 and host.remote_host() ~= "128.185.0.4" then
        local id = prefix .. "hack.connection.wrong-site"
        host.debug("tutorial", 2, "candidate lesson=" .. id)
        host.lesson(id, id .. ".prompt", true)
        return encode(3, true, false, 2)
    end
    local lesson = hack_lessons[step]
    if lesson[2] ~= nil then allowed = lesson[2] end
    if lesson[3] ~= nil then latch = lesson[3] end
    host.debug("tutorial", 2, "candidate lesson=" .. prefix .. lesson[1])
    host.lesson(prefix .. lesson[1], prefix .. lesson[1] .. ".prompt", allowed)
    for _, hint in ipairs(hack_hints[step] or {}) do host.hint(hint) end
    return encode(step, allowed, latch, 2)
end
local function has_file(title, minimum)
    for i = 1, host.file_count() do
        if host.file_title(i) == title then
            if minimum == nil then return true end
            local version = host.file_version(i)
            if version < 0 or version >= minimum then return true end
        end
    end
    return false
end
local function first_task(title)
    for i = 1, host.task_count() do
        if host.task_title(i) == title then return i end
    end
    return 0
end
local function includes(address)
    for i = 1, host.route_count() do
        if host.route_host(i) == address then return true end
    end
    return false
end
local function remote(address, page)
    return host.remote_host() == address and (page == nil or host.remote_page() == page)
end
local hack_panes = {[2]="mission", [59]="memory", [66]="mission", [67]="composer", [69]="none"}
local disconnect_steps = {[4]=true, [10]=true, [27]=true, [41]=true, [62]=true}
local function hack_complete(step, latch, pane, map)
    if hack_panes[step] then return pane == hack_panes[step] end
    if disconnect_steps[step] then return not host.is_connected() end
    if step == 5 then return host.is_connected() end
    if step == 7 or step == 22 or step == 50 then return remote("128.185.0.4", "user-id") end
    if step == 11 then return remote("128.185.0.8") end
    if step == 13 then return remote("128.185.0.8", "main-menu") end
    if step == 17 or step == 33 then return remote("128.185.0.8", "software-sales") end
    if step == 20 then return has_file("Password_Breaker") end
    if step == 24 then return host.software_menu_open() end
    if step == 25 or step == 51 then return first_task("Password_Breaker") ~= 0 end
    if step == 36 then return has_file("Trace_Tracker", 2) end
    if step == 37 then return first_task("Trace_Tracker") ~= 0 end
    if step == 42 then return map == "expanded" end
    if step == 44 then return includes("458.615.48.651") end
    if step == 45 then return includes("234.773.0.666") or host.route_count() == 1 end
    if step == 46 then return includes("128.185.0.8") or host.route_count() == 1 end
    if step == 47 then return includes("128.185.0.4") or host.route_count() == 1 end
    if step == 49 then return remote("128.185.0.4") end
    if step == 52 then return remote("128.185.0.4", "main-menu") end
    if step == 54 then return remote("128.185.0.4", "file-server") end
    if step == 56 then return first_task("File_Copier") ~= 0 end
    if step == 57 or step == 58 then
        local copier = first_task("File_Copier")
        return copier ~= 0 and host.task_phase(copier) == (step == 57 and "downloading" or "destination")
    end
    if step == 60 then
        local selected = host.selected_task()
        return selected ~= 0 and host.task_title(selected) == "File_Copier"
    end
    if step == 61 then return has_file("Uplink test data") end
    if step == 68 then return pane == "composer" and host.attachment_title() == "Uplink test data" end
    return latch
end

local future_lessons = {
    {"future.welcome", true, false},
    {"future.internal.connect", false, nil},
    {"future.internal.login", nil, nil},
    {"future.missions.open", nil, nil},
    {"future.missions.available", true, false},
    {"future.clock.accelerate", nil, false},
    {"future.missions.payment", nil, false},
    {"future.missions.rating", nil, false},
    {"future.missions.neuromancer", nil, false},
    {"future.missions.eligibility", nil, false},
    {"future.missions.close", false, nil},
    {"future.help.intro", true, false},
    {"future.help.open", false, nil},
    {"future.help.security", true, false},
    {"future.help.reference", nil, false},
    {"future.help.tools", nil, false},
    {"future.help.close", false, nil},
    {"future.gateway.intro", true, false},
    {"future.gateway.capacity", nil, false},
    {"future.gateway.open", false, nil},
    {"future.gateway.options", true, false},
    {"future.gateway.exchange", nil, false},
    {"future.gateway.privacy", nil, false},
    {"future.gateway.seizure", nil, false},
    {"future.gateway.restart", nil, false},
    {"future.gateway.security", nil, false},
    {"future.gateway.destroy", nil, false},
    {"future.complete", nil, false},
}
local function enter_future(step, allowed, latch)
    if step == 29 then return suspend(latch) end
    local lesson = future_lessons[step]
    if lesson[2] ~= nil then allowed = lesson[2] end
    if lesson[3] ~= nil then latch = lesson[3] end
    host.debug("tutorial", 2, "candidate lesson=" .. prefix .. lesson[1])
    host.lesson(prefix .. lesson[1], prefix .. lesson[1] .. ".prompt", allowed)
    if step == 6 then
        for _, hint in ipairs({"pause", "normal-speed", "fast-speed", "fastest-speed"}) do host.hint(hint) end
    end
    return encode(step, allowed, latch, 3)
end
local function future_complete(step, latch)
    if step == 2 then return remote("128.185.0.8") end
    if step == 3 or step == 11 then
        local page = host.remote_page()
        return remote("128.185.0.8") and (page == "main-menu" or page == "help-root" or page == "help-menu")
    end
    if step == 4 then return remote("128.185.0.8", "mission-board") end
    if step == 13 then return remote("128.185.0.8", "help-root") end
    if step == 17 then return remote("128.185.0.8", "main-menu") end
    if step == 20 then return remote("128.185.0.8", "gateway-catalogue") end
    return latch
end

local function advance(state, event, pane, map, mail, mission)
    local step, allowed, latch = state & 255, state & 256 ~= 0, state & 512 ~= 0
    local chapter = (state >> 10) & 3
    if event == "start" or event == "recreate" or event == "select-desktop" then
        return enter(1, false, false, mail, mission)
    end
    if event == "select-hack" then return enter_hack(1, false, false) end
    if event == "select-future" then return enter_future(1, false, false) end
    if event == "skip" then return suspend(latch) end
    if step == 0 then return state end
    if event == "continue" then return encode(step, allowed, latch or allowed, chapter) end
    if event ~= "tick" then error("Unknown tutorial event") end
    if chapter == 3 then
        if future_complete(step, latch) then return enter_future(step + 1, allowed, latch) end
        return state
    end
    if chapter == 2 then
        if hack_complete(step, latch, pane, map) then return enter_hack(step + 1, allowed, latch) end
        return state
    end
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
