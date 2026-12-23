-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    register = function(holder, password, confirmation)
        if holder == "" or password == "" or password ~= confirmation then return false end
        holder = host.utf8_prefix(holder, 32)
        if host.holder_exists(holder) then return false end

        local number = host.bank_cursor()
        repeat
            local increment = (host.random(0, 0x7fffffff) * 999999) >> 31
            number = ((number + increment + 0x80000000) & 0xffffffff) - 0x80000000
        until not host.bank_has(number)
        host.accept(holder, host.utf8_prefix(password, 32), number, 0, 0)
        return true
    end
}
