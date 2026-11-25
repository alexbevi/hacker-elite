-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "org.hackerelite.base:plot.directory."
local maiden = "org.hackerelite.base:plot.maiden-flight."
local submission = "org.hackerelite.base:plot.revelation-submission."
local inquiry = "org.hackerelite.base:plot.inquiry."
local tracer = "org.hackerelite.base:plot.tracer."
local darwin = "org.hackerelite.base:plot.darwin."
local jury = "org.hackerelite.base:plot.jury."
local hammer = "org.hackerelite.base:plot.shiny-hammer."
local leader = "org.hackerelite.base:plot.leader."
local infiltration = "org.hackerelite.base:plot.infiltration."
local arc = "internal@ARC.net"
local arunmor = "internal@Arunmor.net"
local arunmor_services = "Arunmor Internal Services Machine"

local function whitespace(byte)
    return byte == 32 or (byte and byte >= 9 and byte <= 13)
end

local function part_index(title, marker)
    if not host.contains_literal(title, marker) then return nil end
    local i = 1
    while whitespace(title:byte(i)) do i = i + 1 end
    while i <= #title and not whitespace(title:byte(i)) do i = i + 1 end
    while whitespace(title:byte(i)) do i = i + 1 end
    local negative = title:byte(i) == 45
    if negative or title:byte(i) == 43 then i = i + 1 end
    local first, part = i, 0
    while i <= #title do
        local byte = title:byte(i)
        if byte < 48 or byte > 57 then break end
        part = part * 10 + byte - 48
        if part > 9 then return nil end
        i = i + 1
    end
    if i == first or (negative and part ~= 0) then return nil end
    return part
end

local function delivery_contents(address, marker, program_title)
    local count = host.delivery_slot_count(address)
    if count < 0 then error("Campaign delivery bank is unavailable") end
    local seen, units, program = {}, 0, false
    for slot = 0, count - 1 do
        local title = host.delivery_slot_title(address, slot)
        if title ~= "" and host.delivery_slot_encryption(address, slot) == 0 then
            if title == program_title then program = true end
            local part = part_index(title, marker)
            if part and not seen[part] then
                units = units + host.delivery_slot_size(address, slot)
                seen[part] = true
            end
        end
    end
    return units, program
end

local function award(units, reader)
    local integer, divide, multiply, truncate = host.ext_integer, host.ext_div, host.ext_mul, host.ext_truncate
    local hundred = integer(100)
    local percent = truncate(multiply(divide(integer(units), integer(50)), hundred))
    local credits = truncate(multiply(divide(integer(percent), hundred), integer(37500)))
    if reader then credits = credits + 12500 end
    return (credits // 100) * 100, percent
end

local function claims_directory_assignment(recipient, body)
    if host.special_assignment_contact(10) ~= recipient then return false end
    local wording = host.special_assignment_description(10)
    return wording ~= "" and host.contains_literal(body, wording)
end

local function start_maiden_flight(date)
    local welcome = host.campaign_player_notice(arc, inquiry .. "arc-sender", maiden .. "welcome-subject", maiden .. "welcome-body", 0)
    host.notice_attach_program(welcome, "Revelation", 3, 1.0, 10)
    host.credit_player(10000, maiden .. "donation")
    if host.campaign_computer_address(arunmor_services) == "" then
        for _ = 1, 2 do
            host.notice(0, "internal@Uplink.net", inquiry .. "sender", inquiry .. "unavailable", inquiry .. "unavailable-details")
        end
        host.continue_reply()
        return false
    end
    host.assign_repeatable_special(5, 6, 10000, arc, maiden .. "employer", maiden .. "assignment", maiden .. "briefing")
    host.set_campaign_phase(2, 2)
    host.schedule_scene(date + 120, 2, 3)
    return true
end

local function finish_maiden_flight(date)
    local target = host.campaign_computer_address(arunmor_services)
    if target == "" then
        host.notice(0, "internal@Uplink.net", inquiry .. "sender", inquiry .. "unavailable", inquiry .. "unavailable-details")
    elseif host.campaign_infection_version(target) > 0 then
        host.complete_repeatable_special(5, true, maiden .. "donation")
        host.notice(0, arc, inquiry .. "arc-sender", maiden .. "arc-accepted", maiden .. "arc-thanks")
        host.set_campaign_faction("arc")
        host.set_campaign_phase(2, 4)
        host.set_campaign_program_version("revelation", 1.0)
        host.set_campaign_program_version("faith", 0.1)
        host.schedule_scene(date + 3600 * (2 + host.random(0, 5)), 3, 1)
    end
    return true
end

local function accept_arunmor_counteroffer(date)
    if host.campaign_scene() ~= 3 or not host.attachment_present() or
        host.attachment_type() ~= 2 or host.attachment_title() ~= "Revelation" then
        return false
    end
    host.set_campaign_program_version("faith", host.attachment_version())
    host.credit_player(15000, maiden .. "arunmor-receipt")
    host.change_player_score("uplink", 10)
    host.change_player_score("neuromancer", 10)
    host.notice(0, arunmor, maiden .. "arunmor-sender", maiden .. "arunmor-accepted", maiden .. "arunmor-thanks")
    host.record_special_completed(0)
    host.set_campaign_faction("arunmor")
    host.set_campaign_phase(2, 4)
    host.schedule_scene(date + 3600 * host.random(0, 11), 3, 1)
    host.continue_reply()
    return false
end

local function receive_revelation()
    if not host.attachment_present() or host.attachment_type() ~= 2 or host.attachment_title() ~= "Revelation" then
        return true
    end

    local version = host.attachment_version()
    local faith = host.campaign_program_version("faith")
    local arunmor_faction = 1
    -- A purchase requires a saved faction, even when the version is newer.
    if host.campaign_state_get("faction", 0) == arunmor_faction or (faith >= 0 and version <= faith) then
        host.notice(0, "Arunmor", submission .. "sender", submission .. "subject", submission .. "already-known")
    elseif faith >= 0 and host.campaign_state_get("faction", arunmor_faction) ~= arunmor_faction then
        host.set_campaign_program_version("faith", version)
        host.credit_player(25000, maiden .. "arunmor-receipt")
        host.change_player_score("uplink", 10)
        host.change_player_score("neuromancer", 10)
        host.notice(0, "Arunmor", submission .. "sender", submission .. "subject", submission .. "purchased")
    end
    return true
end

local function claims_assignment(body, objective, key)
    local description = host.special_assignment_description(objective)
    return (description ~= "" and host.contains_literal(body, description)) or host.contains_literal(body, host.reply_text(key))
end

local function advance_faith(resolution, gain)
    host.campaign_state_set(resolution, 1)
    local faith = host.campaign_program_version("faith")
    if faith >= 0 then host.set_campaign_program_version("faith", faith + gain) end
end

local function finish_tracer(date, body)
    if not claims_assignment(body, 1, tracer .. "assignment") then return false end
    if host.campaign_state_get("tracer-resolved", 0) ~= 0 then return true end
    local target = host.campaign_computer_address("ARC Internal Services Machine")
    if target == "" then
        host.notice(0, "internal@Uplink.net", inquiry .. "sender", inquiry .. "unavailable", inquiry .. "unavailable-details")
    elseif host.tracer_address() ~= target then
        host.notice(0, arunmor, tracer .. "employer", tracer .. "retry", tracer .. "retry-details")
    else
        host.publish_notice(host.notice(0, arunmor, tracer .. "employer", tracer .. "confirmed", tracer .. "confirmed-details"))
        advance_faith("tracer-resolved", 1.0)
        host.complete_special(1, false, tracer .. "receipt")
        host.schedule_scene(date + 3600 * (2 + host.random(0, 5)), 4, 4)
    end
    return true
end

local function finish_leader(date, body)
    if not claims_assignment(body, 2, leader .. "assignment") then return false end
    if host.campaign_state_get("leader-resolved", 0) ~= 0 then return true end
    local target = host.campaign_computer_address(arunmor_services)
    if target == "" then
        host.notice(0, "internal@Uplink.net", inquiry .. "sender", inquiry .. "unavailable", inquiry .. "unavailable-details")
    elseif host.campaign_infection_version(target) >= 0 then
        host.complete_special(2, false, leader .. "receipt")
        host.notice(0, arunmor, leader .. "employer", leader .. "confirmed", leader .. "confirmed-details")
        advance_faith("leader-resolved", 1.0)
        host.schedule_scene(date + 3600 * (2 + host.random(0, 5)), 4, 5)
    end
    return true
end

local function finish_infiltration(date, body)
    if not claims_assignment(body, 3, infiltration .. "assignment") then return false end
    if host.campaign_state_get("infiltration-resolved", 0) ~= 0 then return true end
    local address = host.delivery_bank_address("Arunmor File Server")
    if address == "" then
        host.notice(0, "internal@Uplink.net", inquiry .. "sender", inquiry .. "unavailable", inquiry .. "unavailable-details")
        return true
    end
    local units = delivery_contents(address, "REVELATION")
    if units == 0 then
        host.notice(0, arunmor, infiltration .. "employer", infiltration .. "retry", infiltration .. "retry-details")
        return true
    end
    host.publish_notice(host.campaign_data_notice(arunmor, infiltration .. "employer", infiltration .. "confirmed",
        infiltration .. "confirmed-details", units))
    local integer = host.ext_integer
    local gain = host.ext_truncate(host.ext_mul(host.ext_div(integer(units), integer(90)), integer(3)))
    advance_faith("infiltration-resolved", gain)
    host.complete_special(3, false, infiltration .. "receipt")
    host.schedule_scene(date + 3600 * (2 + host.random(0, 5)), 4, 6)
    return true
end

local function finish_darwin(date, body)
    if not claims_assignment(body, 6, darwin .. "assignment") then return false end
    if host.campaign_state_get("darwin-resolved", 0) ~= 0 then return true end
    local address = host.delivery_bank_address("ARC File Server")
    if address == "" then
        host.notice(0, "internal@Uplink.net", inquiry .. "sender", inquiry .. "unavailable", inquiry .. "unavailable-details")
        return true
    end
    local units = delivery_contents(address, "DARWIN")
    if units == 0 then
        host.notice(0, arc, darwin .. "employer", darwin .. "retry", darwin .. "retry-details")
        return true
    end
    host.publish_notice(host.campaign_data_notice(arc, darwin .. "employer", darwin .. "confirmed", darwin .. "confirmed-details", units))
    host.campaign_state_set("darwin-resolved", 1)
    local revelation = host.campaign_program_version("revelation")
    if revelation >= 0 then host.set_campaign_program_version("revelation", revelation + units // 45) end
    host.complete_special(6, true, darwin .. "receipt")
    host.schedule_scene(date + 3600 * (2 + host.random(0, 5)), 4, 10)
    return true
end

local function jury_bank()
    local address = {}
    for chunk = 1, 4 do
        local bytes = host.campaign_state_get("jury-bank-" .. chunk, 0)
        for shift = 0, 40, 8 do
            local byte = (bytes >> shift) & 255
            if byte == 0 then return table.concat(address) end
            address[#address + 1] = string.char(byte)
        end
    end
    return table.concat(address)
end

local function finish_jury(date, body)
    if not claims_assignment(body, 7, jury .. "assignment") then return false end
    if host.campaign_state_get("jury-resolved", 0) ~= 0 then return true end
    local id = host.campaign_state_get("jury-target", 0)
    local person = id > 0 and host.campaign_person_text(id, "name") or ""
    local home = person ~= "" and host.campaign_person_text(id, "home") or ""
    local bank = jury_bank()
    local slots = host.campaign_log_count(bank)
    if home == "" or slots < 0 then
        host.notice(0, "internal@Uplink.net", inquiry .. "sender", inquiry .. "unavailable", inquiry .. "unavailable-details")
        return true
    end
    local matched, wrong = false, false
    for slot = 0, slots - 1 do
        if host.campaign_log_integer(bank, slot, "type") == 2 and
            host.campaign_log_integer(bank, slot, "suspicious") ~= 0 then
            local endpoint = host.campaign_trace_log(bank, slot, 10)
            if endpoint == home then
                host.campaign_clear_suspicion(bank, slot)
                matched = true
                break
            end
            if endpoint ~= "" then wrong = true end
        end
    end
    if not matched and not host.campaign_has_news(2, person, bank) then
        local kind = wrong and "wrong-person" or "retry"
        host.notice(0, arc, jury .. "employer", jury .. kind, jury .. kind .. "-details")
        return true
    end
    host.publish_notice(host.notice(0, arc, jury .. "employer", jury .. "confirmed", jury .. "confirmed-details"))
    local faith = host.campaign_program_version("faith")
    if faith >= 0 then host.set_campaign_program_version("faith", math.max(faith - 1.0, 0.2)) end
    host.campaign_state_set("jury-resolved", 1)
    host.complete_special(7, true, jury .. "receipt")
    host.schedule_scene(date + 3600 * (2 + host.random(0, 5)), 4, 11)
    return true
end

local function finish_shiny_hammer(date, body)
    if not claims_assignment(body, 8, hammer .. "assignment") then return false end
    if host.campaign_state_get("shiny-hammer-resolved", 0) ~= 0 then return true end
    local target = host.campaign_computer_address("Arunmor Local Area Network")
    if target == "" then
        host.notice(0, "internal@Uplink.net", inquiry .. "sender", inquiry .. "unavailable", inquiry .. "unavailable-details")
        return true
    end
    local running = host.campaign_computer_running(target)
    local deleted = host.campaign_deletion_pending(target)
    if running and not deleted then
        host.notice(0, arc, hammer .. "employer", hammer .. "report", hammer .. "retry-details")
        return true
    end
    local loss, outcome
    if running then
        loss, outcome = 1.0, "deletion-details"
    elseif deleted then
        loss, outcome = 2.0, "complete-details"
    else
        loss, outcome = 0.5, "shutdown-details"
    end
    local faith = host.campaign_program_version("faith")
    if faith >= 0 then host.set_campaign_program_version("faith", math.max(faith - loss, 0.2)) end
    host.publish_notice(host.notice(0, arc, hammer .. "employer", hammer .. "report", hammer .. outcome))
    host.campaign_state_set("shiny-hammer-resolved", 1)
    host.complete_special(8, true, hammer .. "receipt")
    host.schedule_scene(date + 3600 * (2 + host.random(0, 2)), 4, 12)
    return true
end

local function handle_directory(date, recipient, body)
    if not claims_directory_assignment(recipient, body) then return false end
    if host.special_completed(10) == 1 then
        host.publish_notice(host.notice(0, recipient, prefix .. "desk", prefix .. "withdrawn", prefix .. "withdrawn-details"))
        assert(host.withdraw_completed_special(10))
        return true
    end
    local address = host.special_assignment_target(10)
    if address == "" then
        if host.special_assignment_link_count(10) == 0 then return false end
        address = host.special_assignment_link(10, 0)
    end
    local units, reader = delivery_contents(address, "Uplink_Agent_Data", "Uplink_Agent_List")
    if units == 0 then
        host.notice(0, recipient, prefix .. "desk", prefix .. "retry",
            prefix .. (reader and "reader-only" or "no-data"))
    else
        local credits, percent = award(units, reader)
        local notice = host.campaign_delivery_receipt(recipient, prefix .. "desk", prefix .. "paid",
            prefix .. "delivery-summary", percent == 100 and "complete" or "partial", (percent // 10) * 10,
            reader and "included" or "missing", credits)
        host.publish_notice(notice)
        assert(host.complete_special_award(10, credits, 0, -200, prefix .. "receipt"))
        host.schedule_scene(date + 7 * 86400, 13, 1)
    end
    return true
end

local function handle(date, recipient, body)
    local scope = host.reply_scope(10)
    if scope == "assignment" then return handle_directory(date, recipient, body) end
    if scope == "skip" then return false end
    local act = host.campaign_act()
    local campaign_contact = recipient == arc or recipient == arunmor
    if act == 2 then
        if recipient == arunmor then return accept_arunmor_counteroffer(date) end
        if recipient == arc then
            local scene = host.campaign_scene()
            if scene == 1 then return start_maiden_flight(date) end
            if scene == 2 or scene == 3 then return finish_maiden_flight(date) end
            return false
        end
    end
    if act == 3 and recipient == arunmor then
        return receive_revelation()
    end
    if act == 4 then
        if recipient == arunmor and
            (finish_tracer(date, body) or finish_leader(date, body) or finish_infiltration(date, body)) then return true end
        if recipient == arc and host.campaign_faction() == "arc" and
            (finish_darwin(date, body) or finish_jury(date, body) or finish_shiny_hammer(date, body)) then return true end
        if campaign_contact then return true end
    end
    if scope == "combined" and handle_directory(date, recipient, body) then return true end
    if act < 0 and campaign_contact then host.defer_reply() end
    return false
end

return {handle=handle}
