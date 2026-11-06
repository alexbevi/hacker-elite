local prefix = "org.hackerelite.base:desktop.bank.menu."
return {
    start = function()
        host.present(prefix .. "title", prefix .. "subtitle")
        for i, action in ipairs({"account", "statement", "transfer", "loans", "done"}) do
            host.option(action, prefix .. action .. ".label", prefix .. action .. ".tooltip", i * 200)
        end
        return nil
    end,
    activate = function(action)
        host.request(action)
        return nil
    end
}
