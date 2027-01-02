-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(collection)
    if collection == "criminal-records" then
        host.show_name(true, true)
        host.show_history("criminal_history")
    elseif collection == "academic-records" or collection == "social-security-records" then
        host.show_name(true, false)
        host.show_editors(true, false)
    else
        return ""
    end
    return "record"
end

local function empty()
    return ""
end

return { open = empty, compose = empty, handle = handle }
