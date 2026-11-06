local prefix = "org.hackerelite.base:desktop.software."
local categories = {{1, "files"}, {2, "drivers"}, {3, "security"}, {4, "crackers"},
                    {5, "bypassers"}, {6, "lan"}, {10, "other"}}
-- The source model lacks native catalogue metadata. These starting titles are
-- the verified adapter; custom providers can map additional saved identities.
local programs = {
    File_Copier = {category = 1, label = prefix .. "program.file_copier"},
    File_Deleter = {category = 1, label = prefix .. "program.file_deleter"},
    Tutorial = {category = 10, label = prefix .. "program.tutorial"}
}
local available, category, current, has_programs = {}, 0, -1, false
local function sound() host.play_sound("sounds/softwaremenu.wav", 1.0) end
local function entries(indices)
    local step = #indices > 0 and 500 // #indices or 500
    for row, index in ipairs(indices) do
        host.entry(index, programs[host.title(index)].label, prefix .. "version", prefix .. "run.tooltip", (row - 1) * step)
    end
    sound()
end
return {
    start = function()
        for index = 0, host.count() - 1 do
            local title = host.title(index)
            if not programs[title] then
                host.notice(prefix .. "catalogue.unavailable.title", prefix .. "catalogue.unavailable.body", title)
                return nil
            end
            available[programs[title].category] = true
        end
        host.menu("category")
        for row, value in ipairs(categories) do
            local mode = available[value[1]] and value[1] ~= 1 and "click" or "no-press"
            host.category(value[1], prefix .. "category." .. value[2], prefix .. "category." .. value[2] .. ".tooltip", mode, (7 - row) * 83)
        end
        sound()
        return nil
    end,
    browse = function(kind, key, title)
        if kind == "category" then
            if not available[key] or category ~= key or not has_programs then
                host.menu("program")
                local chosen, positions = {}, {}
                for index = 0, host.count() - 1 do
                    local name = host.title(index)
                    if programs[name] and programs[name].category == key and available[key] then
                        local position = positions[name]
                        if not position then
                            chosen[#chosen + 1], positions[name] = index, #chosen + 1
                        elseif host.version(index) > host.version(chosen[position]) then
                            chosen[position] = index
                        end
                    end
                end
                if available[key] then
                    entries(chosen)
                    category = key
                elseif has_programs then
                    category = 0
                end
                has_programs = #chosen > 0
                host.select_category(category)
            end
            current = -1
            host.anchor(-1, false)
        elseif kind == "program" and current ~= key then
            host.menu("version")
            current = key
            host.anchor(key, true)
        end
        return nil
    end,
    advance = function(elapsed, is_current, title)
        if elapsed > 1000 then
            host.anchor(current, false)
            if is_current then
                local copies = {}
                for index = 0, host.count() - 1 do
                    if host.title(index) == title then copies[#copies + 1] = index end
                end
                if #copies > 1 then host.menu("version"); entries(copies) end
            end
        end
        return nil
    end,
    activate = function(title, version)
        for index = 0, host.count() - 1 do
            if host.title(index) == title and host.version(index) == version then
                host.unavailable(title, version, programs[title].label, prefix .. "unavailable.title", prefix .. "unavailable.body")
                return nil
            end
        end
        host.close()
        return nil
    end,
    dismiss = function(reason)
        if reason == "blank" then host.close() end
        return nil
    end
}
