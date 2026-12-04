-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "org.hackerelite.base:news.arrest."
local function prepare(new_world)
    if new_world then host.capture_news() end
    return nil
end
local function resolve(kind)
    if kind == "arrest" then
        host.status(1)
        host.arrest_news()
    elseif kind == "shot-by-feds" then
        host.status(2)
    end
    return nil
end
local headlines = {
    innocent = {"crime", "fraud", "raid"},
    amateur = {"amateur", "redhanded", "parttime"},
    experienced = {"experienced", "underground", "ranked"},
    leader = {"ringleader", "demigod", "leader"}
}
local function scaled_draw(bound)
    return (host.random(0, 0x7fffffff) * bound) >> 31
end
local function arrest()
    local rank = host.uplink()
    local group = rank == 0 and "innocent" or rank < 3 and "amateur" or rank < 11 and "experienced" or "leader"
    local headline = headlines[group][scaled_draw(3) + 1]
    local details = group
    if rank == 0 then
        local endings = {"trial", "campaign"}
        details = details .. "." .. endings[scaled_draw(2) + 1]
    end
    local address = " "
    if host.address_known() then address = host.address() end
    host.news(2, host.actor_name(), address, prefix .. "headline." .. group .. "." .. headline,
        prefix .. "details." .. details)
    host.text("details", "reason", host.reason())
    host.text("details", "person", host.actor_name())
    if rank ~= 0 then host.text("details", "alias", host.alias()) end
    return nil
end
return {prepare = prepare, resolve = resolve, arrest = arrest}
