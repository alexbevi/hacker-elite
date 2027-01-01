-- SPDX-License-Identifier: GPL-3.0-or-later
return {evaluate=function(payer, amount)
    if not host.destination_known() then return "unsupported" end
    local amount_text, other_payers = tostring(amount), {}
    for i = 0, host.log_count() - 1 do
        if host.log_exists(i) and host.log_type(i) == 7 then
            if (host.log_data_mask(i) & 6) ~= 6 then return "unsupported" end
            if host.log_data(i, 1) == amount_text then
                local owner = host.log_data(i, 2)
                if owner == payer then return "paid" end
                other_payers[owner] = true
            end
        end
    end
    if not host.player_handle_known() then return "unsupported" end
    if host.player_handle() ~= payer then return "unpaid" end
    if not host.links_known() then return "unsupported" end
    -- A completed unsuccessful scan validated every original type-7 row. Reuse
    -- its matching names while retaining the native deferred linked-owner order.
    for i = 0, host.linked_count() - 1 do
        local state = host.owner_state(i)
        if state == "unavailable" then return "unsupported" end
        if state == "known" and other_payers[host.owner(i)] then return "paid" end
    end
    return "unpaid"
end}
