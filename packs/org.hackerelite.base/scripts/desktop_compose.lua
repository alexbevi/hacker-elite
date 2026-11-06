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
    choose_contact = function(index)
        local to = host.fit("to", host.contact(index))
        host.animate("to", to, #to * 50)
        host.close_addresses()
        return nil
    end,
    choose_file = function(index)
        local title = host.file_title(index)
        local slot = -1
        for current = 0, host.live_file_count() - 1 do
            if host.live_file_title(current) == title then
                local candidate = host.live_file_slot(current)
                if slot < 0 or candidate < slot then slot = candidate end
            end
        end
        host.attach_file(slot, prefix .. "file.attached", prefix .. "file.none")
        host.close_files()
        return nil
    end,
    activate = function(action)
        if action == "close" then host.close()
        elseif action == "clear" then
            host.replace(" ", " ", " ", true)
            host.attachment_label(prefix .. "file.none")
        elseif action == "send" then host.unavailable(prefix .. "send.unavailable.title", prefix .. "send.unavailable.body")
        elseif action == "to" then
            if host.addresses_open() then host.close_addresses()
            else
                local count = host.contact_count()
                if count == 0 then host.address_empty(prefix .. "address.empty")
                else
                    for index = 0, count - 1 do
                        host.address_row(index, prefix .. "address.contact", prefix .. "address.tooltip", index * (500 // count))
                    end
                end
            end
        elseif action == "file" then
            if host.files_open() then host.close_files()
            else
                local count = host.file_count()
                if count == 0 then host.file_empty(prefix .. "files.empty")
                else
                    local files = {}
                    for index = 0, count - 1 do files[#files + 1] = {index = index, slot = host.file_slot(index)} end
                    table.sort(files, function(a, b) return a.slot < b.slot end)
                    for position, file in ipairs(files) do
                        host.file_row(file.index, prefix .. "files.title", prefix .. "files.tooltip", (position - 1) * (500 // count))
                    end
                end
            end
        end
        return nil
    end
}
