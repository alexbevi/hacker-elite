-- SPDX-License-Identifier: GPL-3.0-or-later
local excluded = {Player=true, Government=true, Uplink=true, ["Sample Company"]=true,
    ARC=true, Arunmor=true, ["Darwin Research Associates"]=true}

local function admits(act, scene)
    return (act == 1 and ((scene >= 1 and scene <= 5) or scene == 7 or scene == 8)) or
        (act == 2 and scene >= 1 and scene <= 3) or (act == 3 and scene >= 1 and scene <= 4) or
        (act == 4 and scene >= 1 and scene <= 15) or (act == 5 and scene >= 1 and scene <= 7) or
        (act == 6 and scene >= 1 and scene <= 3) or (scene == 1 and (act == 12 or act == 13))
end

local inquiry = "org.hackerelite.base:plot.inquiry."
local inquiry_password = "relayarchive"
local warning_row = 2
local warning_recipient = "all-agents@Uplink.net"
local inquiry_file = "r7-manifest.dat"
local warning_cancelled_key = "inquiry-warning-cancelled"

local function scaled_draw(bound)
    return (host.random(0, 0x7fffffff) * bound) >> 31
end

local function inquiry_warning_cancelled()
    return host.campaign_state_get(warning_cancelled_key, 0) == 1 or
        host.personal_mail_cancelled(warning_row, warning_recipient)
end

local function inquiry_unavailable()
    host.notice(0, "Problems@UplinkCorporation.net", inquiry .. "sender", inquiry .. "unavailable", inquiry .. "unavailable-details")
end

local function open_inquiry(date)
    host.set_campaign_phase(1, 2)
    host.news(0, inquiry .. "headline", inquiry .. "details")
    local lead, second, lead_score, second_score
    for i = 1, host.agent_count() do
        if host.agent_status(i) == 0 then
            local score = host.agent_uplink_score(i)
            if not lead or score >= lead_score then
                second, second_score = lead, lead_score
                lead, lead_score = i, score
            elseif not second or score >= second_score then
                second, second_score = i, score
            end
        end
    end
    if lead and second then
        host.remember_agent("opening-runner-up", second)
        host.remember_agent("opening-lead", lead)
        if host.agent_home_available(lead) then
            host.protect_agent_home(lead, inquiry_password, 50, 0)
            host.schedule_scene(date + 4 * 86400 + 3600 * scaled_draw(12), 1, 3)
            return
        end
    end
    inquiry_unavailable()
end

local function continue_inquiry(date)
    host.set_campaign_phase(1, 3)
    if not host.agent_news(0, inquiry .. "doubts-headline", inquiry .. "doubts-details", "opening-runner-up") then
        inquiry_unavailable()
        return
    end
    host.schedule_scene(date + 2 * 86400 + 3600 * scaled_draw(12), 1, 4)
end

local function record_inquiry_logs(date)
    host.set_campaign_phase(1, 4)
    if not host.agent_pair_news(0, inquiry .. "response-headline", inquiry .. "response-details",
            "opening-lead", "opening-runner-up") then
        inquiry_unavailable()
        return
    end
    local mainframe = host.scene_log_address("ARC Central Mainframe")
    if mainframe == "" then
        inquiry_unavailable()
        return
    end
    local locations = host.location_count()
    for _, detail in ipairs({"deleted-engine", "deleted-samples", "deleted-notes"}) do
        local source = host.location_address(scaled_draw(locations) + 1)
        host.append_scene_log(mainframe, source, " ", inquiry .. detail)
    end
    host.schedule_scene(date + 7 * 86400 + 3600 * scaled_draw(12), 1, 5)
end

local function record_inquiry_loss(date)
    host.set_campaign_phase(1, 5)
    local lead = host.remembered_agent_by_name("opening-lead")
    if lead == 0 then
        inquiry_unavailable()
        return
    end
    local mainframe = host.scene_log_address("ARC Central Mainframe")
    if mainframe == "" then
        inquiry_unavailable()
        return
    end
    host.connect_agent(lead, mainframe)
    host.append_scene_log(mainframe, "unknown", "unknown", inquiry .. "copied-manifest")
    local home = host.agent_personal_address(lead)
    if home == "" then
        inquiry_unavailable()
        return
    end
    host.try_deposit_agent_file(lead, inquiry_file, 3, 5, 0.7, 5)
    host.queue_repeatable_personal_mail(home, 1, "internal@ARC.net", inquiry .. "handover-subject", inquiry .. "handover-body")
    host.queue_repeatable_personal_mail(home, warning_row, warning_recipient, inquiry .. "alert-subject", inquiry .. "alert-body")
    host.set_agent_status(lead, 2)
    host.agent_news(0, inquiry .. "loss-headline", inquiry .. "loss-details", "opening-lead")
    host.schedule_scene(date + 5 * 86400 + 3600 * scaled_draw(12), 1, 7)
end

local function deliver_inquiry_warning(date)
    host.set_campaign_phase(1, 7)
    if not inquiry_warning_cancelled() then
        local lead = host.remembered_agent_by_name("opening-lead")
        if lead == 0 then
            inquiry_unavailable()
            return
        end
        local mainframe = host.campaign_computer_address("ARC Central Mainframe")
        if mainframe == "" then
            inquiry_unavailable()
            return
        end
        local home = host.agent_personal_address(lead)
        local pending_address = host.personal_mail_state(home, warning_row) == "pending" and home or ""
        local notice = host.deliver_agent_mail(lead, pending_address, warning_row, inquiry .. "warning-sender",
            inquiry .. "warning-subject", inquiry .. "warning-body")
        if notice ~= 0 then
            host.notice_link(notice, mainframe)
            host.notice_code(notice, mainframe, host.agent_alias(lead), inquiry_password)
        end
        if not host.agent_home_available(lead) then
            inquiry_unavailable()
            return
        end
    end
    host.schedule_scene(date + 3600 * (2 + scaled_draw(12)), 1, 8)
end

local function report_inquiry_warning(date)
    host.set_campaign_phase(1, 8)
    if not inquiry_warning_cancelled() then
        host.news(0, inquiry .. "warning-headline", inquiry .. "warning-details")
    end
    host.schedule_scene(date + 3 * 86400 + 3600 * scaled_draw(12), 2, 1)
end

local function close_inquiry(date)
    host.set_campaign_phase(2, 1)
    local warning_cancelled = inquiry_warning_cancelled()
    local discard_files, discard_logs, discard_records = 1, 2, 4
    local discard_recent_hacks, discard_mail, clear_infection = 8, 16, 32
    local retain_tracking = 64
    local effects = discard_files | discard_logs | discard_records | discard_recent_hacks |
        discard_mail | clear_infection | retain_tracking
    if not host.close_saved_agent_home("opening-lead", effects, inquiry .. "closed-title",
            inquiry .. "closed-subtitle", inquiry .. "closed-body") then
        inquiry_unavailable()
        return
    end
    if warning_cancelled then
        host.campaign_state_set(warning_cancelled_key, 1)
    end
    host.set_campaign_program_version("revelation", 1.0)
    local branch, subject_agent = nil, 0
    if host.gateway_has_file(inquiry_file) then
        branch = "manifest"
    elseif warning_cancelled then
        subject_agent = host.remembered_agent_by_name("opening-lead")
        if subject_agent == 0 then
            inquiry_unavailable()
            return
        end
        branch = "cancelled"
    elseif host.campaign_state_get("site-visited", 0) ~= 0 then
        branch = "visit"
    end
    if branch then
        host.campaign_player_notice("internal@ARC.net", inquiry .. "arc-sender",
            inquiry .. "arc-" .. branch .. "-subject", inquiry .. "arc-" .. branch .. "-body", subject_agent)
    end
    host.schedule_scene(date + 7 * 86400 + 3600 * scaled_draw(12), 2, 2)
end

local arc, unaligned, arunmor = -1, 0, 1
local function faction()
    return host.campaign_state_get("faction", unaligned)
end

local function infect_and_report(address, version)
    local attempts = host.infection_attempts()
    local headline = attempts >= 0 and attempts < 2 and "company.first" or attempts == 2 and "company.second" or "later"
    local report = "org.hackerelite.base:plot.launch."
    local stop_computer, format_files, clear_logs = 1, 2, 4
    host.infect_computer_effects_with_news(address, version, stop_computer | format_files | clear_logs,
        report .. "headline." .. headline, report .. "details.partial", headline ~= "later")
end

local function launch_arunmor_infection(date)
    host.set_campaign_phase(2, 2)
    if faction() ~= unaligned then return end
    local target = host.campaign_computer_address("Arunmor Internal Services Machine")
    if target == "" then
        inquiry_unavailable()
        return
    end
    host.count_infection_attempt()
    infect_and_report(target, 1.0)
    host.set_campaign_program_version("faith", 0.2)
    host.schedule_scene(date + 3600 * host.random(0, 11), 3, 1)
end

local function report_arunmor_incident(date)
    host.set_campaign_phase(3, 1)
    host.expire_special(5)
    local incident = "org.hackerelite.base:plot.arunmor-incident."
    if faction() == arunmor then
        host.notice(0, "internal@ARC.net", inquiry .. "arc-sender", incident .. "warning-subject", incident .. "warning-body")
        host.news(0, incident .. "response-headline", incident .. "response-details")
    else
        host.news(0, incident .. "headline", incident .. "details")
    end
    host.schedule_scene(date + 86400 + 3600 * host.random(0, 11), 3, 2)
end

local function publish_program_versions(date)
    host.set_campaign_phase(3, 2)
    local report = "org.hackerelite.base:plot.version-report."
    host.news(0, report .. "research-headline", report .. "research-details")
    host.news(0, report .. "service-headline", report .. "service-details")
    local uplink = host.campaign_computer_address("Uplink Internal Services System")
    host.version_report_row("faith", "org.hackerelite.base:remote.internal.versions.faith")
    host.version_report_row("revelation", "org.hackerelite.base:remote.internal.versions.revelation")
    if uplink == "" or not host.publish_version_report(uplink) then
        inquiry_unavailable()
        return
    end
    host.schedule_scene(date + 2 * 86400 + 3600 * host.random(0, 11), 3, 3)
end

local function report_arunmor_findings(date)
    host.set_campaign_phase(3, 3)
    local findings = "org.hackerelite.base:plot.arunmor-findings."
    local details = faction() == arunmor and "aligned-details" or "open-details"
    host.news(0, findings .. "headline", findings .. details)
    host.schedule_scene(date + 2 * 86400 + 3600 * host.random(0, 11), 3, 4)
end

local function report_arc_investigation(date)
    host.set_campaign_phase(3, 4)
    local investigation = "org.hackerelite.base:plot.arc-investigation."
    if not host.agent_name_news(0, investigation .. "headline", investigation .. "named-details", "opening-lead") then
        host.news(0, investigation .. "headline", investigation .. "generic-details")
    end
    host.schedule_scene(date + 2 * 86400 + 3600 * host.random(0, 11), 4, 1)
end

local function delivery_login()
    local letters = {}
    for i = 4, 1, -1 do letters[i] = string.char(97 + host.random(0, 25)) end
    return "temp" .. table.concat(letters)
end

local function issue_tracer(date)
    host.set_campaign_phase(4, 1)
    local source = host.delivery_server("Arunmor")
    host.try_delivery_program(source, "RevelationTracer", 3, 1.0, 0)
    local login = delivery_login()
    local password = "tracer"
    host.append_delivery_account(source, login, password, 3)
    local target = host.campaign_computer_address("ARC Internal Services Machine")
    if target == "" then
        inquiry_unavailable()
        inquiry_unavailable()
        return
    end
    local tracer = "org.hackerelite.base:plot.tracer."
    local direct = faction() == arunmor
    local mission = host.issue_repeatable_program_delivery(1, 10, 10000, "internal@Arunmor.net", tracer .. "employer",
        tracer .. "assignment", tracer .. "briefing", target, source, login, password,
        direct and "" or tracer .. "overview", 10, 99)
    host.special_mission_contact_terms(mission, 11000, tracer .. "money", tracer .. "target", tracer .. "security")
    if not direct then host.schedule_scene(date + 7 * 86400 + 3600 * host.random(0, 1), 4, 13) end
    host.schedule_scene(date + 4 * 86400 + 3600 * host.random(0, 4), 4, 7)
end

local function issue_leader(date)
    host.set_campaign_phase(4, 2)
    local target = host.campaign_computer_address("Arunmor Internal Services Machine")
    local source = target ~= "" and host.campaign_computer_address("Arunmor File Server") or ""
    if source == "" then
        inquiry_unavailable()
        inquiry_unavailable()
        return
    end
    -- The assignment is still issued if the existing bank has no room.
    host.try_delivery_program(source, "Revelation", 3, 1.0, 0)
    local login, password = delivery_login(), "takemetoyourleader"
    host.append_delivery_account(source, login, password, 3)
    local leader = "org.hackerelite.base:plot.leader."
    local direct = faction() == arunmor
    local mission = host.issue_repeatable_credentialed_delivery(2, 10, 30000, "internal@Arunmor.net", leader .. "employer",
        leader .. "assignment", leader .. "briefing", target, source, login, password,
        direct and "" or leader .. "overview", 10, 99)
    host.special_mission_contact_terms(mission, 33000, leader .. "money", leader .. "target", leader .. "security")
    if not direct then host.schedule_scene(date + 7 * 86400 + 3600 * host.random(0, 1), 4, 14) end
    host.schedule_scene(date + 4 * 86400 + 3600 * host.random(0, 4), 4, 8)
end

local function issue_infiltration(date)
    host.set_campaign_phase(4, 3)
    local target = host.campaign_computer_address("ARC Local Area Network")
    local source = target ~= "" and host.campaign_computer_address("Arunmor File Server") or ""
    if source == "" then
        inquiry_unavailable()
        inquiry_unavailable()
        return
    end
    local login, password = delivery_login(), "infiltrate"
    host.append_delivery_account(source, login, password, 3)
    for index = 0, 8 do
        host.deposit_mission_data(target, "ARC-REVELATION " .. index .. ".dat", 10, 5)
    end
    local infiltration = "org.hackerelite.base:plot.infiltration."
    local direct = faction() == arunmor
    local mission = host.issue_repeatable_credentialed_delivery(3, 10, 30000, "internal@Arunmor.net", infiltration .. "employer",
        infiltration .. "assignment", infiltration .. "briefing", target, source, login, password,
        direct and "" or infiltration .. "overview", 10, 99)
    host.special_mission_contact_terms(mission, 33000, infiltration .. "money", infiltration .. "target", infiltration .. "security")
    if not direct then host.schedule_scene(date + 7 * 86400 + 3600 * host.random(0, 1), 4, 15) end
    host.schedule_scene(date + 4 * 86400 + 3600 * host.random(0, 4), 4, 9)
end

local function issue_darwin(date)
    host.set_campaign_phase(4, 7)
    if faction() == arc then
        local target = host.campaign_computer_address("Darwin Research Associates Local Area Network")
        if target == "" then
            inquiry_unavailable()
            inquiry_unavailable()
            return
        end
        local source = host.delivery_server("ARC")
        local login, password = delivery_login(), "darwin"
        host.append_delivery_account(source, login, password, 3)
        local company = host.campaign_computer_company(target)
        for index = 0, 8 do
            host.deposit_mission_data(target, company:sub(1, 4) .. "-DARWIN " .. index .. ".dat", 10, 5)
        end
        local darwin = "org.hackerelite.base:plot.darwin."
        host.issue_repeatable_credentialed_delivery(6, 10, 15000, "internal@ARC.net", darwin .. "employer",
            darwin .. "assignment", darwin .. "briefing", target, source, login, password, "", 0, 0)
    else
        host.campaign_state_set("darwin-resolved", 1)
        local revelation = host.campaign_program_version("revelation")
        if revelation >= 0 then host.set_campaign_program_version("revelation", revelation + 2.0) end
        host.schedule_scene(date + 3600 * host.random(0, 5), 4, 10)
    end
    host.schedule_scene(date + 4 * 86400 + 3600 * host.random(0, 11), 4, 2)
end

local function jury_person()
    local people = {}
    for i = 1, host.scene_person_count() do
        if host.scene_person_targetable(i) and host.scene_person_status(i) == 0 then
            people[#people + 1] = i
        end
    end
    if #people == 0 then return host.create_scene_person() end
    return host.scene_person_id(people[host.random(1, #people)])
end

local function jury_bank()
    local banks, first_named = {}, {}
    for i = 1, host.scene_computer_count() do
        local name = host.scene_computer_text(i, "name")
        local target = first_named[name] or i
        first_named[name] = target
        if (host.scene_computer_type(target) & 8) ~= 0 and host.scene_computer_available(target) and
            host.scene_computer_text(target, "company") ~= "Government" then
            banks[#banks + 1] = target
        end
    end
    if #banks > 0 then return host.scene_computer_text(banks[host.random(1, #banks)], "address") end

    local companies, eligible = {}, false
    for position = 1, host.company_count() do
        local index = host.company_index(position)
        local name = host.company_name(index)
        companies[position] = not excluded[name] and host.company_type(index) ~= 0 and name
        eligible = eligible or not not companies[position]
    end
    if not eligible then return "" end
    local company
    repeat company = companies[host.random(1, #companies)] until company
    return host.create_scene_public_bank(company)
end

local function reduce_faith(resolution)
    host.campaign_state_set(resolution, 1)
    local faith = host.campaign_program_version("faith")
    if faith >= 0 then host.set_campaign_program_version("faith", math.max(faith - 1.0, 0.2)) end
end

local function issue_jury(date)
    host.set_campaign_phase(4, 8)
    if faction() == arc then
        local person = jury_person()
        host.campaign_state_set("jury-target", person)
        host.remember_scene_person_name("jury-target", person)
        if person == 0 or not host.scene_person_has_home(person) then
            inquiry_unavailable()
            return
        end
        local bank = jury_bank()
        if bank == "" then
            inquiry_unavailable()
            return
        end
        for chunk = 1, 4 do
            host.campaign_state_set("jury-bank-" .. chunk, host.scene_address_chunk(bank, chunk))
        end
        local jury = "org.hackerelite.base:plot.jury."
        host.assign_repeatable_special_person_at(7, 10, 20000, "internal@ARC.net", jury .. "employer",
            jury .. "assignment", jury .. "briefing", person, bank)
    else
        reduce_faith("jury-resolved")
        host.schedule_scene(date + 3600 * host.random(0, 2), 4, 11)
    end
    host.schedule_scene(date + 4 * 86400 + 3600 * host.random(0, 11), 4, 3)
end

local function issue_shiny_hammer(date)
    host.set_campaign_phase(4, 9)
    if faction() == arc then
        local target = host.campaign_computer_address("Arunmor Local Area Network")
        if target == "" then
            inquiry_unavailable()
            inquiry_unavailable()
            return
        end
        local company = host.campaign_computer_company(target)
        for index = 0, 9 do
            local title = company:sub(1, 4) .. "-FAITH " .. index .. ".dat"
            local size = host.random(1, 10)
            local encryption = host.random(0, 4)
            host.deposit_mission_data(target, title, size, encryption)
        end
        local hammer = "org.hackerelite.base:plot.shiny-hammer."
        host.assign_repeatable_special(8, 15, 30000, "internal@ARC.net", hammer .. "employer",
            hammer .. "assignment", hammer .. "briefing")
    else
        reduce_faith("shiny-hammer-resolved")
        host.schedule_scene(date + 3600 * host.random(0, 2), 4, 12)
    end
    host.schedule_scene(date + 10 * 86400 + 3600 * host.random(0, 11), 5, 1)
end

local launch = "org.hackerelite.base:plot.revelation-launch."
local investigation = {
    {article="statement", days=7},
    {article="verdict", days=4},
    {article="retrospective"}
}

local function assign_grand_tour(revelation)
    local sender = "internal@ARC.net"
    local tracker = host.notice(0, sender, launch .. "arc-sender", launch .. "tracker-subject", launch .. "tracker-details")
    host.notice_attach_program(tracker, "Revelation_Tracker", 3, 1.0, 10)
    local payload = host.notice(0, sender, launch .. "arc-sender", launch .. "payload-subject", launch .. "payload-details")
    host.notice_attach_program(payload, "Revelation", 3, revelation, 10)
    host.assign_repeatable_special_for_player(9, 20, 50000, sender, launch .. "arc-sender", launch .. "grand-tour", launch .. "grand-tour-brief")
end

local function assign_counterattack(faith)
    local source = host.campaign_computer_address("Arunmor File Server")
    if source == "" then
        inquiry_unavailable()
        inquiry_unavailable()
        return false
    end
    host.format_delivery_bank(source)
    host.try_delivery_program(source, "Revelation_Tracker", 3, 1.0, 10)
    host.try_delivery_program(source, "Faith", 3, faith, 10)
    local login, password = delivery_login(), "faithinchaos"
    host.append_delivery_account(source, login, password, 3)
    host.assign_repeatable_special_delivery_with_credentials(4, 20, 50000, "internal@Arunmor.net", "org.hackerelite.base:world.company.name",
        launch .. "counterattack", launch .. "counterattack-brief", source, login, password)
    return true
end

local function launch_revelation_at_random_site(version)
    local target = host.choose_infection_target(6)
    if version <= 1.0 then
        infect_and_report(target, version)
    else
        host.infect_computer_effects(target, version, 0)
    end
end

local function outbreak_interval(lead, opponent)
    local number, subtract, truncate = host.ext_number, host.ext_sub, host.ext_truncate
    return truncate(subtract(number(3.0), subtract(number(lead), number(opponent))))
end

local function launch_revelation(date)
    host.set_campaign_phase(5, 2)
    for _, objective in ipairs({1, 2, 3, 6, 7, 8}) do host.expire_special(objective) end
    local alignment = faction()
    if alignment ~= arc and alignment ~= arunmor then
        host.schedule_scene(date + 3600 * host.random(0, 1), 5, 4)
        return
    end

    local revelation = host.campaign_program_version("revelation")
    local faith = host.campaign_program_version("faith")
    if revelation <= 0 or faith < 0 or (alignment == arunmor and faith == 0) then
        inquiry_unavailable()
        return
    end
    local lead, opponent, deadline
    if alignment == arc then
        assign_grand_tour(revelation)
        host.set_campaign_speed(1)
        lead, opponent, deadline = faith, revelation, 15
    else
        if not assign_counterattack(faith) then return end
        host.set_campaign_speed(1)
        for _ = 1, 3 do launch_revelation_at_random_site(revelation) end
        lead, opponent, deadline = revelation, faith, 10
    end
    host.schedule_scene(date + 60 * outbreak_interval(lead, opponent), 5, 5)
    host.schedule_scene(date + 60 * deadline, 5, 6)
end

local function continue_outbreak(date)
    host.set_campaign_phase(5, 5)
    if host.campaign_state_get("skip-outbreak-tick", 0) ~= 0 then
        host.campaign_state_set("skip-outbreak-tick", 0)
        return
    end
    local alignment = faction()
    if alignment ~= arc and alignment ~= arunmor then return end
    local revelation = host.campaign_program_version("revelation")
    local faith = host.campaign_program_version("faith")
    if revelation <= 0 or faith < 0 then
        inquiry_unavailable()
        return
    end

    local minutes
    if alignment == arunmor then
        launch_revelation_at_random_site(revelation)
        minutes = outbreak_interval(revelation, faith)
    else
        local infected = host.tracked_infection_count()
        if infected > 0 then
            local target = (host.random(0, 0x7fffffff) * infected) >> 31
            host.run_tracked_faith(target + 1, faith)
        end
        minutes = outbreak_interval(faith, revelation)
    end
    host.schedule_scene(date + 60 * math.max(minutes, 1), 5, 5)
end

local function close_outbreak_window()
    host.set_campaign_phase(5, 6)
    host.campaign_state_set("skip-outbreak-tick", 1)
    host.arm_campaign_recovery()
    local alignment = faction()
    local deadline = "org.hackerelite.base:plot.revelation-deadline."
    if alignment == arc then
        host.end_campaign(deadline .. "arc-defeat")
    elseif alignment == arunmor then
        host.notice(0, "internal@Arunmor.net", deadline .. "arunmor", deadline .. "raid", deadline .. "raid-details")
    end
end

local function finish_grand_tour()
    host.set_campaign_phase(5, 7)
    host.campaign_state_set("revelation-released", 1)
    local victory = "org.hackerelite.base:plot.revelation-victory."
    local arc_contact = host.repeatable_special_assignment_contact(9) == "internal@ARC.net"
    host.complete_repeatable_special(9, arc_contact, victory .. "receipt")
    host.record_campaign_win_code(victory .. "description", "ARC")
    host.end_campaign(victory .. "ending")
end

local function expire_arunmor_offer(date, scene, objective, bulletin, resolution, gain)
    host.set_campaign_phase(4, scene)
    if not host.expire_special_offer(objective) then return end
    host.schedule_scene(date + 3600 * host.random(0, 5), 4, bulletin)
    host.campaign_state_set(resolution, 1)
    local faith = host.campaign_program_version("faith")
    if faith >= 0 then host.set_campaign_program_version("faith", faith + gain) end
end

local function delivery_company()
    local pool, eligible = {}, false
    for position = 1, host.company_count() do
        local company = host.company_index(position)
        local name = host.company_name(company)
        pool[position] = not excluded[name] and host.company_type(company) ~= 0 and name
        eligible = eligible or pool[position] ~= false
    end
    if not eligible then return nil end
    local company
    repeat company = pool[host.random(1, #pool)] until company
    return company
end

local function account_password()
    local bytes, words, start = host.delivery_wordlist(), {}, nil
    for i = 1, #bytes + 1 do
        local byte = string.byte(bytes, i)
        if byte == 0 then error("NUL in delivery password pool") end
        if byte == nil or byte == 32 or (byte >= 9 and byte <= 13) then
            if start then
                words[#words + 1] = string.sub(bytes, start, i - 1)
                start = nil
            end
        elseif not start then
            start = i
        end
    end
    if #words == 0 then error("Empty delivery password pool") end
    local capacity = 100 * ((#words + 99) // 100)
    local slot
    repeat slot = host.random(1, capacity) until slot <= #words
    return words[slot]
end

local function run(date, act, scene)
    if not admits(act, scene) then error("Scene handler is unavailable") end
    if act == 1 and scene == 1 then
        host.set_campaign_phase(1, 1)
        host.set_campaign_program_version("revelation", 0.2)
        host.schedule_scene(host.date(2010, 3, 25, scaled_draw(12)), 1, 2)
        return nil
    end
    if act == 1 and scene == 2 then
        open_inquiry(date)
        return nil
    end
    if act == 1 and scene == 3 then
        continue_inquiry(date)
        return nil
    end
    if act == 1 and scene == 4 then
        record_inquiry_logs(date)
        return nil
    end
    if act == 1 and scene == 5 then
        record_inquiry_loss(date)
        return nil
    end
    if act == 1 and scene == 7 then
        deliver_inquiry_warning(date)
        return nil
    end
    if act == 1 and scene == 8 then
        report_inquiry_warning(date)
        return nil
    end
    if act == 2 and scene == 1 then
        close_inquiry(date)
        return nil
    end
    if act == 2 and scene == 2 then
        launch_arunmor_infection(date)
        return nil
    end
    if act == 2 and scene == 3 then
        host.set_campaign_phase(2, 3)
        local counteroffer = "org.hackerelite.base:plot.maiden-flight."
        host.campaign_player_notice("internal@Arunmor.net", counteroffer .. "arunmor-sender",
            counteroffer .. "counteroffer-subject", counteroffer .. "counteroffer-body", 0)
        return nil
    end
    if act == 3 and scene == 1 then
        report_arunmor_incident(date)
        return nil
    end
    if act == 3 and scene == 2 then
        publish_program_versions(date)
        return nil
    end
    if act == 3 and scene == 3 then
        report_arunmor_findings(date)
        return nil
    end
    if act == 3 and scene == 4 then
        report_arc_investigation(date)
        return nil
    end
    if act == 4 and scene == 1 then
        issue_tracer(date)
        return nil
    end
    if act == 4 and scene == 2 then
        issue_leader(date)
        return nil
    end
    if act == 4 and scene == 3 then
        issue_infiltration(date)
        return nil
    end
    if act == 4 and scene == 4 then
        host.set_campaign_phase(4, 4)
        local tracer = "org.hackerelite.base:plot.tracer."
        host.news(0, tracer .. "news-headline", tracer .. "news-details")
        return nil
    end
    if act == 4 and scene == 5 then
        host.set_campaign_phase(4, 5)
        local leader = "org.hackerelite.base:plot.leader."
        host.news(0, leader .. "news-headline", leader .. "news-details")
        return nil
    end
    if act == 4 and scene == 6 then
        host.set_campaign_phase(4, 6)
        local infiltration = "org.hackerelite.base:plot.infiltration."
        host.news(0, infiltration .. "news-headline", infiltration .. "news-details")
        return nil
    end
    if act == 4 and scene == 7 then
        issue_darwin(date)
        return nil
    end
    if act == 4 and scene == 8 then
        issue_jury(date)
        return nil
    end
    if act == 4 and scene == 9 then
        issue_shiny_hammer(date)
        return nil
    end
    if act == 4 and scene == 10 then
        host.set_campaign_phase(4, 10)
        local darwin = "org.hackerelite.base:plot.darwin."
        host.news(0, darwin .. "news-headline", darwin .. "news-details")
        return nil
    end
    if act == 4 and scene == 11 then
        host.set_campaign_phase(4, 11)
        local jury = "org.hackerelite.base:plot.jury."
        host.news(0, jury .. "news-headline", jury .. "news-details")
        return nil
    end
    if act == 4 and scene == 12 then
        host.set_campaign_phase(4, 12)
        local hammer = "org.hackerelite.base:plot.shiny-hammer."
        host.news(0, hammer .. "news-headline", hammer .. "news-details")
        return nil
    end
    if act == 4 and scene == 13 then
        expire_arunmor_offer(date, 13, 1, 4, "tracer-resolved", 1.0)
        return nil
    end
    if act == 4 and scene == 14 then
        expire_arunmor_offer(date, 14, 2, 5, "leader-resolved", 1.0)
        return nil
    end
    if act == 4 and scene == 15 then
        expire_arunmor_offer(date, 15, 3, 6, "infiltration-resolved", 2.0)
        return nil
    end
    if act == 5 and scene == 1 then
        host.set_campaign_phase(5, 1)
        host.news(0, launch .. "warning-headline", launch .. "warning-details")
        host.schedule_scene(date + 3600 * host.random(0, 5), 5, 2)
        return nil
    end
    if act == 5 and scene == 2 then
        launch_revelation(date)
        return nil
    end
    if act == 5 and (scene == 3 or scene == 4) then
        host.set_campaign_phase(5, scene)
        local outcome = scene == 3 and "contained" or "outbreak"
        host.news(0, launch .. outcome .. "-headline", launch .. outcome .. "-details")
        host.schedule_scene(date + 2 * 86400 + 3600 * host.random(0, 11), 6, 1)
        return nil
    end
    if act == 5 and scene == 5 then
        continue_outbreak(date)
        return nil
    end
    if act == 5 and scene == 6 then
        close_outbreak_window()
        return nil
    end
    if act == 5 and scene == 7 then
        finish_grand_tour()
        return nil
    end
    if act == 6 then
        host.set_campaign_phase(6, scene)
        local report = investigation[scene]
        local article = "org.hackerelite.base:plot.revelation-investigation." .. report.article
        host.news(0, article .. "-headline", article .. "-details")
        if report.days then
            host.schedule_scene(date + report.days * 86400 + 3600 * host.random(0, 11), 6, scene + 1)
        end
        return nil
    end
    if act == 13 then
        for _ = 1, 5 do host.set_random_person_status(2) end
        host.news(0, "org.hackerelite.base:plot.directory.losses-headline",
            "org.hackerelite.base:plot.directory.losses-details")
        return nil
    end
    if host.special_completed(10) ~= 0 or host.special_assigned(10) then return nil end
    local company = delivery_company()
    if not company then return nil end
    local address = host.delivery_server(company)
    local password = account_password()
    local login = delivery_login()
    host.append_delivery_account(address, login, password, 3)
    host.assign_special_delivery_with_credentials(10, 0, 10, "internal@" .. company .. ".net",
        "org.hackerelite.base:world.company.name", "org.hackerelite.base:plot.directory.assignment",
        "org.hackerelite.base:plot.directory.credentialed-briefing", address, login, password)
    return nil
end

local function visits(company)
    if company ~= "ARC" or host.campaign_state_get("site-visited", 0) ~= 0 then return false end
    host.campaign_state_set("site-visited", 1)
    return true
end

return {admits=admits, run=run, visits=visits}
