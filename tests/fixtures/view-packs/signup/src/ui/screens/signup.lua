-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(page, address, first, count, selected, changed, onboarding, ...)
    assert(type(onboarding) == "boolean" and address == "" and select("#", ...) == 0)
    for index, role in ipairs({"name", "password", "confirmation"}) do
        local id = "preview_" .. role
        host.region(id, 150, 90 + index * 28, 200, 20, "edit", "")
        host.editor(role, id, role == "name" and "boxed" or "password")
    end
    host.text("preview_done", "hacker-elite:registration.done", "button", 250, 260, 100, 20, "accept", "")
    host.inputs("", "preview_done")
    host.feedback("password", "hacker-elite:registration.error.title", "hacker-elite:registration.error.password")
    return "form"
end

local function handle(page, action, running, onboarding, ...)
    assert(type(running) == "boolean" and type(onboarding) == "boolean" and select("#", ...) == 0)
    if action == "accept" then host.command("submit", "") end
    return page
end

return { open = function() return "preview" end, handle = handle, compose = compose }
