-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    prepare = function(new_session)
        if new_session then
            if not host.known("instance_id") then host.set("instance_id", 0) end
            if not host.known("proximity") then host.set("proximity", 0) end
            if not host.known("progress") then host.progress_counters(0, 0) end
            if not host.known("definition_value") and host.definition_available() then
                host.set("definition_value", host.definition_value())
            end
        elseif host.known("definition_value") and host.value("definition_value") < 0 then
            host.set("definition_value", 0)
        end
        return nil
    end
}
