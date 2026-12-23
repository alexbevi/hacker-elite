-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:desktop.gateway."

local function button(address, choice)
    host.text(choice.id .. address, prefix .. choice.label, "clipped-button",
              choice.x, 350, 50, 20, choice.action, prefix .. choice.tooltip)
end

local function new(spec)
    local function compose(page, address)
        host.region("dialogscreen", 0, 0, 0, 0, "", "")
        host.text("dialogscreen_maintitle", prefix .. spec.title, "title", 80, 60, 350, 25, "", "")
        host.text("dialogscreen_subtitle", prefix .. spec.subtitle, "subtitle", 80, 80, 350, 20, "", "")
        local body = spec.body
        host.text(body.id, prefix .. body.key, body.style, body.x, body.y, body.width, body.height, "", "")
        for _, choice in ipairs(spec.choices) do button(address, choice) end
        return "form"
    end

    local function handle(page, action)
        for _, choice in ipairs(spec.choices) do
            if action == choice.action then
                host.command(choice.command, choice.target)
                break
            end
        end
        return page
    end

    return {
        open = function() return spec.page end,
        compose = compose,
        handle = handle,
    }
end

local function acknowledgement(spec)
    return new {
        page = spec.page,
        title = spec.title,
        subtitle = spec.subtitle,
        body = {
            id = "text2 0 0", key = spec.message, style = "text",
            x = spec.x, y = 210, width = spec.width, height = 15,
        },
        choices = {
            {
                id = spec.id, label = "ok", tooltip = "continue.tooltip", x = 300,
                action = "ok", command = spec.command, target = spec.target,
            },
        },
    }
end

return { new = new, acknowledgement = acknowledgement }
