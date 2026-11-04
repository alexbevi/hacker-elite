local number, index, last
return {
    start = function(target)
        number, index, last = target, 1, 0
        for digit = 1, 9 do host.cache_sound("sounds/" .. digit .. ".wav") end
        host.show(100, 100)
        return nil
    end,
    advance = function(now)
        if ((now - last) & 0xffffffff) <= 109 then return nil end
        last = now
        if index > #number then host.complete(); return nil end
        local digit
        repeat
            digit = string.byte(number, index)
            index = index + 1
        until (digit >= 49 and digit <= 57) or index > #number
        if digit >= 49 and digit <= 57 then
            host.display(string.sub(number, 1, index - 1), digit - 48)
            host.play_sound("sounds/" .. string.char(digit) .. ".wav", 0.25)
        end
        return nil
    end
}
