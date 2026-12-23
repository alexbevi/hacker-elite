-- SPDX-License-Identifier: GPL-3.0-or-later
local server = (...).public_server
local key = "hacker-elite:registration."
local returning = "hacker-elite:desktop.public.registration."
local fields = {"name", "password", "confirmation"}

local function editors(prefix, onboarding)
    for index, role in ipairs(fields) do
        local id = prefix .. (onboarding and role == "confirmation" and "password2" or role)
        local label = key .. role
        local y = 140 + (index - 1) * 30
        local style = role == "name" and (onboarding and "text" or "boxed") or "password"
        host.text(id .. "_label", label .. ".label", onboarding and "button" or "center",
                  80, y, 170, 20, "", onboarding and label .. ".tooltip" or "")
        host.region(id, 270, y, 170, 20, "edit", onboarding and label .. ".input-tooltip" or "")
        host.editor(role, id, style)
    end
    host.text(prefix .. "done", key .. "done", "button", 270, 400, 100, 20,
              "submit", onboarding and key .. "done-tooltip" or "")
    host.inputs(onboarding and key .. "name.placeholder" or "", prefix .. "done")
end

local function feedback(onboarding)
    if not onboarding then
        host.feedback("registered", returning .. "registered.title", returning .. "registered.body")
        return
    end
    local error = key .. "error."
    for _, reason in ipairs({"registered", "username", "characters", "reserved", "password",
                             "mismatch", "invalid-name", "duplicate", "io"}) do
        host.feedback(reason, error .. "title", error .. reason)
    end
end

local function draw(address, onboarding)
    local prefix = onboarding and "registration_" or "publicserver_registration_"
    host.text(prefix .. "maintitle", key .. "title", "title", 80, 60, 350, 25, "", "")
    host.text(prefix .. "subtitle", key .. "subtitle", "subtitle", 80, 80, 350, 20, "", "")
    host.text(prefix .. "moretext", onboarding and key .. "body" or returning .. "privacy",
              "body", 80, 270, 360, 100, "", "")
    editors(prefix, onboarding)
    feedback(onboarding)
end

local function destination(action, running, onboarding)
    if action ~= "submit" then return end
    if onboarding then
        host.command("submit", "")
    else
        host.command("feedback", "registered")
    end
end

return server.screen("registration", draw, destination)
