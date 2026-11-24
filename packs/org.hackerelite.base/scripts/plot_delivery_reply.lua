-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "org.hackerelite.base:plot.directory."
local fragment = "Uplink_Agent_Data"

local function whitespace(byte)
    return byte == 32 or (byte and byte >= 9 and byte <= 13)
end

local function part_index(title)
    local has_marker = false
    for i = 1, #title - #fragment + 1 do
        if title:sub(i, i + #fragment - 1) == fragment then
            has_marker = true
            break
        end
    end
    if not has_marker then return nil end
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

local function award(units, reader)
    local integer, divide, multiply, truncate = host.ext_integer, host.ext_div, host.ext_mul, host.ext_truncate
    local hundred = integer(100)
    local percent = truncate(multiply(divide(integer(units), integer(50)), hundred))
    local credits = truncate(multiply(divide(integer(percent), hundred), integer(37500)))
    if reader then credits = credits + 12500 end
    return (credits // 100) * 100
end

local function delivery_address(recipient, body)
    local objective = 10
    if host.special_assignment_contact(objective) ~= recipient or host.special_assignment_link_count(objective) ~= 1 then
        return nil
    end
    local wording = host.special_assignment_description(objective)
    if wording ~= "" and host.contains_literal(body, wording) then
        return host.special_assignment_link(objective, 0)
    end
end

local function start_maiden_flight(date)
    local arc = "internal@ARC.net"
    local contact = "org.hackerelite.base:plot.maiden-flight."
    local arc_sender = "org.hackerelite.base:plot.inquiry.arc-sender"
    local welcome = host.campaign_player_notice(arc, arc_sender, contact .. "welcome-subject", contact .. "welcome-body", 0)
    host.notice_attach_program(welcome, "Revelation", 3, 1.0, 10)
    host.credit_player(10000, contact .. "donation")
    if host.campaign_computer_address("Arunmor Internal Services Machine") == "" then
        local inquiry = "org.hackerelite.base:plot.inquiry."
        for _ = 1, 2 do
            host.notice(0, "internal@Uplink.net", inquiry .. "sender", inquiry .. "unavailable", inquiry .. "unavailable-details")
        end
        return true
    end
    host.assign_special(5, 6, 10000, arc, contact .. "employer", contact .. "assignment", contact .. "briefing")
    host.set_campaign_phase(2, 2)
    host.schedule_scene(date + 120, 2, 3)
    return true
end

local function handle(date, recipient, body)
    if recipient == "internal@ARC.net" and host.campaign_act() == 2 and host.campaign_scene() == 1 then
        return start_maiden_flight(date)
    end
    local address = delivery_address(recipient, body)
    if not address then
        if recipient == "internal@ARC.net" or recipient == "internal@Arunmor.net" then host.defer_reply() end
        return false
    end
    local count = host.delivery_slot_count(address)
    if count < 0 then error("Directory delivery bank is unavailable") end
    local seen, units, reader = {}, 0, false
    for slot = 0, count - 1 do
        local title = host.delivery_slot_title(address, slot)
        if title ~= "" and host.delivery_slot_encryption(address, slot) == 0 then
            if title == "Uplink_Agent_List" then reader = true end
            local part = part_index(title)
            if part and not seen[part] then
                units = units + host.delivery_slot_size(address, slot)
                seen[part] = true
            end
        end
    end
    if units == 0 then
        host.notice(0, recipient, prefix .. "desk", prefix .. "retry",
            prefix .. (reader and "reader-only" or "no-data"))
    elseif host.complete_special_award(10, award(units, reader), 0, -200, prefix .. "receipt") then
        host.notice(0, recipient, prefix .. "desk", prefix .. "paid",
            prefix .. (reader and "paid-with-reader" or "paid-without-reader"))
        host.schedule_scene(date + 7 * 86400, 13, 1)
    end
    return true
end

return {handle=handle}
