local prefix = "org.hackerelite.base:desktop.status."
local uplink = {"rating.uplink.unregistered", "rating.uplink.registered", "rating.uplink.beginner", "rating.uplink.novice", "rating.uplink.confident", "rating.uplink.intermediate", "rating.uplink.skilled", "rating.uplink.experienced", "rating.uplink.knowledgeable", "rating.uplink.uber_skilled", "rating.uplink.professional", "rating.uplink.elite", "rating.uplink.mage", "rating.uplink.expert", "rating.uplink.veteran", "rating.uplink.techno_mage", "rating.uplink.terminal"}
local neuromancer = {"rating.neuromancer.morally_bankrupt", "rating.neuromancer.sociopathic", "rating.neuromancer.indiscriminate", "rating.neuromancer.notorious", "rating.neuromancer.untrustworthy", "rating.neuromancer.neutral", "rating.neuromancer.aggressive", "rating.neuromancer.single_minded", "rating.neuromancer.activist", "rating.neuromancer.anarchic", "rating.neuromancer.revolutionary"}
return {
    start = function()
        local u, n = host.value("uplink-rating"), host.value("neuromancer-rating")
        if not uplink[u + 1] or not neuromancer[n + 1] then error("Unsupported agent rating") end
        host.present(prefix .. "title", prefix .. "close.tooltip", prefix .. "heading.ratings", prefix .. "heading.criminal")
        host.caption("uplink", prefix .. "uplink", 17 - u, host.text(prefix .. uplink[u + 1]), 50)
        host.caption("neuromancer", prefix .. "neuromancer", 0, host.text(prefix .. neuromancer[n + 1]), 50)
        host.caption("legal", prefix .. "none", 0, "", 50)
        return nil
    end,
    activate = function(action)
        if action == "close" then host.request_close() end
        return nil
    end
}
