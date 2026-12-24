-- SPDX-License-Identifier: GPL-3.0-or-later
local dialler = { interval = 109 }
local keys = { "one", "two", "three", "four", "five", "six", "seven", "eight", "nine" }

function dialler.cache()
    for digit in ipairs(keys) do host.cache(digit .. ".wav") end
end

function dialler.prepare(x, y)
    host.group_panel("dialler.bg", x - 10, y - 10, 120, 140)
    for digit, key in ipairs(keys) do
        local path = "dialler/" .. key
        local column, row = (digit - 1) % 3, (digit - 1) // 3
        host.group_image("dialler." .. key, tostring(digit), path .. ".tif", path .. "_h.tif",
                         x + column * 36, y + row * 36, 29, 29)
    end
    host.group_field("dialler.number", x, y + 108, 101, 15)
end

function dialler.advance(address, index)
    if index > #address then return nil end
    while index <= #address do
        local digit = address:sub(index, index)
        index = index + 1
        if digit >= "1" and digit <= "9" then
            host.group_text("dialler.number", address:sub(1, index - 1))
            host.group_highlight("dialler." .. keys[tonumber(digit)])
            host.play(digit .. ".wav", 25)
            break
        end
    end
    host.wait(dialler.interval)
    return tostring(index)
end

return dialler
