-- SPDX-License-Identifier: GPL-3.0-or-later

local function address_from(text)
    for i = 1, #text do
        if text:byte(i) == 10 then
            return text:sub(1, i - 1)
        end
    end
    return text
end

local function resolve(text, probe)
    local match = host.locate(address_from(text))
    if probe then
        if match == "computer" then
            host.report()
        end
    elseif match ~= "missing" then
        host.add_link()
        if host.display() == 0 then
            host.set_display(1)
        end
        host.located()
    end
    return nil
end

return {resolve = resolve}
