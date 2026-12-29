-- SPDX-License-Identifier: GPL-3.0-or-later

local caption = "hacker-elite:access-log.file-access"

local function draw_below(bound)
    return (host.random(0, 0x7fffffff) * bound) >> 31
end

local function update(computers)
    if draw_below(1000) == 0 then
        local count = host.location_count()
        local source = draw_below(count) + 1
        assert(host.add_log(1, source, caption, "storage"))
        if computers == 2 then
            host.add_log(2, source, caption, "inorder")
        elseif computers == 3 then
            host.add_log(2, count + 1, caption, "storage")
        end
    end
    return nil
end

return {update = update}
