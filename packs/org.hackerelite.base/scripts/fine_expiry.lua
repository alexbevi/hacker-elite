-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    check=function(now)
        local i=0
        while i<host.mission_count() do
            if host.mission_type(i)==20 and now>host.due(i) then
                host.fail(i)
            else
                i=i+1
            end
        end
        return nil
    end,
    next_deadline=function(previous,initial)
        if initial then return previous end
        return previous+1440*60
    end
}
