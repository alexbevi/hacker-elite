local prefix = "org.hackerelite.base:desktop.compose."
return {
    start = function()
        for _, key in ipairs({"title", "to", "subject", "close", "clear", "send"}) do
            host.label(key, prefix .. key, key == "subject" and "" or prefix .. key .. ".tooltip")
        end
        local attachment = host.attachment()
        if attachment == "" then host.label("file", prefix .. "file.none", prefix .. "file.tooltip")
        else host.file(prefix .. "file.attached", attachment, prefix .. "file.tooltip") end
        for _, key in ipairs({"to", "subject", "body"}) do
            host.field(key, host.value(key), key == "body" and "" or prefix .. "field." .. key .. ".tooltip")
        end
        host.scroll(prefix .. "scroll.up", prefix .. "scroll.track", prefix .. "scroll.down")
        return nil
    end,
    prefill = function(to, subject, body)
        subject = host.fit("subject", subject)
        host.animate("to", to, 1)
        host.animate("subject", subject, #subject * 50)
        host.animate("body", body, 1000)
        return nil
    end,
    activate = function(action)
        if action == "close" then host.close()
        elseif action == "clear" then
            host.replace(" ", " ", " ", true)
            host.attachment_label(prefix .. "file.none")
        elseif action == "send" then host.unavailable(prefix .. "send.unavailable.title", prefix .. "send.unavailable.body")
        elseif action == "to" or action == "file" then host.unavailable(prefix .. "picker.unavailable.title", prefix .. "picker.unavailable.body") end
        return nil
    end
}
