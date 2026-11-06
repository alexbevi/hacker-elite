local prefix = "org.hackerelite.base:desktop.gateway."
local page
local function present(kind)
    if kind == "started" then
        host.show_gateway(kind, prefix .. "blank", prefix .. "blank", prefix .. "started",
            prefix .. "ok", prefix .. "continue.tooltip", "", "")
    elseif kind == "setup" then
        host.show_gateway(kind, prefix .. "title", prefix .. "setup.subtitle", prefix .. "setup.body",
            prefix .. "yes", prefix .. "tutorial.tooltip", prefix .. "no", prefix .. "skip.tooltip")
    elseif kind == "login" then
        host.show_gateway(kind, prefix .. "title", prefix .. "login.subtitle", prefix .. "login.body",
            prefix .. "ok", prefix .. "continue.tooltip", "", "")
    end
    page = kind
end
return {
    start = function(kind)
        present(kind)
        return nil
    end,
    request = function(source, action)
        if source == "toolbar" and action == "send-mail" then
            if host.composer_open() then host.set_local("none"); host.play_sound("sounds/close.wav", 0.25)
            else host.open_composer() end
        elseif source == "composer" and action == "close" then
            host.set_local("none")
            host.play_sound("sounds/close.wav", 0.25)
        elseif source == "notification" and action == "mail" then
            host.open_mail()
        elseif source == "notification" and action == "close" then
            host.set_local("none")
            host.play_sound("sounds/close.wav", 0.25)
        elseif source == "mail" and action == "reply" then
            host.open_reply()
        elseif source == "mail" and action == "close" then
            host.set_local("none")
            host.play_sound("sounds/close.wav", 0.25)
        elseif source == "toolbar" and action == "software" then
            host.set_software(not host.software_open())
        elseif source == "toolbar" and (action == "finance" or action == "hardware" or action == "memory" or action == "status" or action == "none") then
            host.set_local(action)
            if action == "none" then host.play_sound("sounds/close.wav", 0.25) end
        elseif (source == "finance" or source == "hardware" or source == "memory" or source == "status") and action == "close" then
            host.set_local("none")
            host.play_sound("sounds/close.wav", 0.25)
        elseif source == "hardware" and action == "layout" then
            if not host.layout_open() then
                host.set_layout("open")
                host.play_sound("sounds/close.wav", 0.25)
            end
        elseif source == "gateway-layout" and action == "close" then
            host.set_layout("closed")
            host.play_sound("sounds/close.wav", 0.25)
        elseif source == "finance" and action == "account" then
            if host.account_available() then host.dial_account()
            else host.show_message("org.hackerelite.base:desktop.destination.unavailable.title",
                "org.hackerelite.base:desktop.destination.unavailable.body") end
        elseif source == "connection" and action == "account-complete" then
            if host.account_available() then host.connect_account("menu")
            else host.show_message("org.hackerelite.base:desktop.destination.unavailable.title",
                "org.hackerelite.base:desktop.destination.unavailable.body") end
        elseif source == "bank" then
            if host.bank_available() then
                if action == "account" or action == "menu" then host.show_bank(action)
                else host.show_message("org.hackerelite.base:desktop.bank.unavailable.title",
                    "org.hackerelite.base:desktop.bank.unavailable.body") end
            else host.show_message("org.hackerelite.base:desktop.destination.unavailable.title",
                "org.hackerelite.base:desktop.destination.unavailable.body") end
        elseif source == "gateway" and action == "continue" then
            if page == "started" then present("setup")
            elseif page == "login" or page == "disconnected" then host.show_links("", ""); page = "links" end
        elseif source == "gateway" and page == "setup" then
            if action == "skip" then host.show_links("", ""); page = "links"
            elseif action == "tutorial" then
                host.show_links(prefix .. "tutorial.title", prefix .. "tutorial.body")
                page = "links"
            end
        elseif source == "links" and action == "connect" then
            local address = host.link_address()
            if host.link_destination(address) == "unavailable" then
                host.show_message("org.hackerelite.base:desktop.destination.unavailable.title",
                    "org.hackerelite.base:desktop.destination.unavailable.body")
            else host.dial_link(address) end
        elseif source == "connection" and action == "quick-complete" then
            local destination = host.link_destination(host.link_address())
            if destination == "unavailable" then
                host.show_message("org.hackerelite.base:desktop.destination.unavailable.title",
                    "org.hackerelite.base:desktop.destination.unavailable.body")
            else
                page = destination == "gateway" and "links" or "about"
                host.connect_link(page)
            end
        elseif source == "map" and action == "connect" then
            if host.destination() == "unavailable" then
                host.show_message("org.hackerelite.base:desktop.destination.unavailable.title",
                    "org.hackerelite.base:desktop.destination.unavailable.body")
            else host.dial_map() end
        elseif source == "connection" and action == "complete" then
            local destination = host.destination()
            if destination == "unavailable" then
                host.show_message("org.hackerelite.base:desktop.destination.unavailable.title",
                    "org.hackerelite.base:desktop.destination.unavailable.body")
            else
                page = destination == "gateway" and "links" or "about"
                host.connect_route(page)
            end
        elseif source == "public-server" then
            if action == "registration" then
                host.show_message("org.hackerelite.base:desktop.public.registration.unavailable.title",
                    "org.hackerelite.base:desktop.public.registration.unavailable.body")
            else host.show_public(action); page = action end
        elseif source == "map" and action == "disconnect" then
            host.disconnect(prefix .. "blank", prefix .. "blank", prefix .. "disconnected.body",
                prefix .. "ok", prefix .. "disconnected.tooltip", 2000)
            page = "disconnected"
        elseif source == "map" and (action == "expand" or action == "close") then
            host.set_map(action == "expand" and "expanded" or "compact")
            host.play_sound("sounds/close.wav", 0.25)
        elseif action ~= "none" and action ~= "close" then
            host.show_message("org.hackerelite.base:desktop.unavailable.title", "org.hackerelite.base:desktop.unavailable.body")
        end
        return nil
    end
}
