local prefix = "org.hackerelite.base:desktop.memory."
local files = {}
local function file_at(slot)
    for index, file in ipairs(files) do
        if slot >= file.slot and slot < file.slot + file.size then return index end
    end
    return 0
end
local function refresh()
    files = {}
    for index = 1, host.value("software-count") do
        files[index] = {slot = host.software_slot(index), size = host.software_size(index),
            title = host.software_title(index), version = host.software_version(index)}
    end
    local capacity, offset = host.value("capacity"), host.value("offset")
    host.capacity(prefix .. "capacity", capacity)
    for row = 1, host.value("rows") do
        local slot = offset + row - 1
        if slot < capacity then
            local group = file_at(slot)
            local first = group ~= 0 and file_at(slot - 1) ~= group
            local last = group ~= 0 and file_at(slot + 1) ~= group
            host.row(row, group == 0 and "empty" or "program", group, first, last, prefix .. "slot", slot)
            if first then
                host.label(row, prefix .. "file", files[group].title, prefix .. "version", files[group].version)
            end
        elseif slot == capacity * 5 then
            host.notice(row, prefix .. "ruined")
        else
            host.row(row, "hidden", 0, false, false, "", 0)
        end
    end
end
return {
    start = function()
        host.present(prefix .. "title", prefix .. "close.tooltip", prefix .. "scroll.up",
            prefix .. "scroll.track", prefix .. "scroll.down")
        refresh()
        return nil
    end,
    refresh = function() refresh(); return nil end,
    activate = function(action, row)
        if action == "close" then host.request_close()
        elseif action == "hover" then host.highlight(file_at(host.value("offset") + row - 1)) end
        return nil
    end
}
