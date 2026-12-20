-- SPDX-License-Identifier: GPL-3.0-or-later
local launch_details = { "blocked", "protected", "partial", "unprotected" }

local function launch(version, trace)
    if not host.launch_infection_effects or host.infection_version() ~= 0 then return end
    local running, systems = host.infection_running_systems(), host.infection_systems()
    local exposure = 1
    if running ~= systems then exposure = running == 0 and 3 or 2 end
    if trace == 2 then exposure = 0
    elseif trace == 1 then exposure = exposure - 1 end
    local stop_computer, format_files, clear_logs = 1, 2, 4
    local effects = version <= 1 and (stop_computer | format_files | clear_logs) or 0
    host.launch_infection_effects(exposure > 0, effects)
    if version <= 1 then
        local attempts = host.infection_attempts()
        local headline = attempts >= 0 and attempts < 2 and "company.first" or attempts == 2 and "company.second" or "later"
        host.infection_news("org.hackerelite.base:plot.launch.headline." .. headline,
            "org.hackerelite.base:plot.launch.details." .. launch_details[exposure + 1], headline ~= "later")
    end
end

local function execute(date, address, title, version, trace)
    local executable = string.lower(title)
    if executable == "revelation" then
        launch(version, trace)
        return nil
    end
    if executable == "revelationtracer" then
        host.install_tracer()
        return nil
    end
    if executable ~= "faith" then return nil end
    local infection = host.infection_version()
    if infection < 0 then return nil end
    if infection > 0 and infection <= version then
        host.disinfect()
        return nil
    end
    local cutoff = math.max(33, math.floor((1 - (infection - version) * 0.5) * 100))
    local roll = (host.random(0, 0x7fffffff) * 100) >> 31
    if roll <= cutoff and infection > 0 then host.disinfect() end
    return nil
end

local function recover(date, address, version, remaining)
    if remaining ~= 0 or host.campaign_recovery_gate() ~= 1 or host.campaign_faction() ~= "arunmor" or
        host.special_completed(4) ~= 0 then return nil end

    local deadline = "org.hackerelite.base:plot.revelation-deadline."
    local notice = host.notice(0, "internal@Arunmor.net", deadline .. "arunmor",
        deadline .. "recovered", deadline .. "recovered-details")
    host.publish_notice(notice)
    local arc_contact = host.special_assignment_contact(4) == "internal@ARC.net"
    host.complete_special(4, arc_contact, deadline .. "receipt")
    host.record_campaign_win_code(deadline .. "victory", "ARU")
    host.schedule_scene(date + 3 * 3600, 5, 3)
    return nil
end

local function observe(date, address, active, attempts)
    if active > 19 then
        host.schedule_scene(date + 10, 5, 7)
        host.revelation_release()
        host.campaign_state_set("revelation-released", 1)
    end
    return nil
end

return {
    initialize=function()
        host.set_campaign_program_version("revelation", 0.2)
        host.set_campaign_program_version("faith", 0.0)
        host.campaign_state_set("faction", 0)
        local hour = (host.random(0, 0x7fffffff) * 12) >> 31
        host.schedule_scene(host.date(2010, 3, 25, hour), 1, 2)
        return nil
    end,
    recover=recover,
    observe=observe,
    execute=execute
}
